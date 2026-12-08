/**
 * @file bmp_display.h
 * @author Len Peschko (2840024), Lars Taddey (2880138) - HAW Hamburg
 * @brief BMP decoding and display
 * delta codes can leave image area, line_finish makes sure its in the LCD area
 */

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include "bmp_display.h"
#include "BMP_types.h"
#include "errorhandler.h"
#include "headers.h"
#include "input.h"
#include "LCD_GUI.h"
#include "lcd.h"
#include "read.h"

#define SCALE_DOWN_SHIFT 16U

static inline uint32_t num_div_scale_down(uint32_t num,
                                          uint32_t scale_down_multiplier) {
   // approximate division; the product wraps at 32 bits.
   return (num * scale_down_multiplier) >> SCALE_DOWN_SHIFT;
}

static inline void block_finish(uint32_t *block_sum, uint32_t x_display_offset,
                                uint32_t x_block, uint32_t count,
                                uint32_t scale_down,
                                uint32_t scale_down_multiplier,
                                uint32_t *lines_sum) {
   uint32_t r_sum = *block_sum >> 22;
   uint32_t g_sum = (*block_sum >> 10) & 0xfffU;
   uint32_t b_sum = *block_sum & 0x3ffU;
   uint32_t r = count == scale_down
                   ? num_div_scale_down(r_sum, scale_down_multiplier)
                   : r_sum / count;
   uint32_t g = count == scale_down
                   ? num_div_scale_down(g_sum, scale_down_multiplier)
                   : g_sum / count;
   uint32_t b = count == scale_down
                   ? num_div_scale_down(b_sum, scale_down_multiplier)
                   : b_sum / count;
   uint32_t output_x = x_display_offset + x_block;
   if (output_x < LCD_WIDTH) {
      lines_sum[output_x] += (r << 22) | (g << 10) | b;
   }
   *block_sum = 0;
}

static inline void pixel_set(uint32_t x_new, uint32_t color,
                             uint32_t x_display_offset, uint32_t scale_down,
                             uint32_t scale_down_multiplier,
                             uint32_t *block_phase,
                             uint32_t *block_sum, uint32_t *lines_sum) {
   *block_sum += color;
   if (++*block_phase == scale_down) {
      *block_phase = 0;
      uint32_t x_relative = x_new - x_display_offset;
      block_finish(block_sum, x_display_offset,
                   num_div_scale_down(x_relative - scale_down,
                                      scale_down_multiplier),
                   scale_down, scale_down, scale_down_multiplier, lines_sum);
   }
}

/*
 * parse and check header
 */
static const char *header_parse(BITMAPFILEHEADER *file_header,
                                BITMAPINFOHEADER *info_header,
                                char *lcd_print_buffer,
                                size_t lcd_print_buffer_size) {
   int header_status = read_hdrs();
   if (header_status == READ_ERR) {
      return "unexpected end of file";
   }
   if (
      header_status != EOK ||
      get_file_hdr(file_header) != EOK ||
      get_info_hdr(info_header) != EOK
   ) {
      return "invalid BMP header";
   }

   snprintf(lcd_print_buffer, lcd_print_buffer_size, "File size: %" PRIu32 " bytes",
            file_header->bfSize);
   lcdPrintlnS(lcd_print_buffer);

   snprintf(lcd_print_buffer, lcd_print_buffer_size,
            "Pixel data offset: %" PRIu32 " bytes", file_header->bfOffBits);
   lcdPrintlnS(lcd_print_buffer);

   snprintf(lcd_print_buffer, lcd_print_buffer_size, "DIB header size: %" PRIu32 " bytes",
            info_header->biSize);
   lcdPrintlnS(lcd_print_buffer);

   snprintf(lcd_print_buffer, lcd_print_buffer_size,
            "Image width: %" PRIu32 " pixels",
            (uint32_t)info_header->biWidth);
   lcdPrintlnS(lcd_print_buffer);

   snprintf(lcd_print_buffer, lcd_print_buffer_size,
            "Image height: %" PRIu32 " pixels",
            (uint32_t)info_header->biHeight);
   lcdPrintlnS(lcd_print_buffer);

   if (info_header->biBitCount != 8) {
      return "bpp must be 8";
   }
   if (info_header->biCompression != BI_RLE8) {
      return "compression must be RLE8";
   }

   snprintf(lcd_print_buffer, lcd_print_buffer_size, "Image size: %" PRIu32 " bytes",
            info_header->biSizeImage);
   lcdPrintlnS(lcd_print_buffer);
   snprintf(lcd_print_buffer, lcd_print_buffer_size, "X pixels per meter: %" PRIu32,
            (uint32_t)info_header->biXPelsPerMeter);
   lcdPrintlnS(lcd_print_buffer);
   snprintf(lcd_print_buffer, lcd_print_buffer_size, "Y pixels per meter: %" PRIu32,
            (uint32_t)info_header->biYPelsPerMeter);
   lcdPrintlnS(lcd_print_buffer);

   snprintf(lcd_print_buffer, lcd_print_buffer_size,
            "Color table length: %" PRIu32 " colors", info_header->biClrUsed);
   lcdPrintlnS(lcd_print_buffer);

   snprintf(lcd_print_buffer, lcd_print_buffer_size,
            "Important color count: %" PRIu32, info_header->biClrImportant);
   lcdPrintlnS(lcd_print_buffer);

   return NULL;
}

static void line_finish(uint32_t *x, int32_t y, uint32_t line_first_rest,
                       uint32_t scale_down, uint32_t scale_down_multiplier,
                       uint32_t x_display_offset, uint32_t y_display_offset,
                       bool force_draw, uint32_t *block_sum,
                       uint32_t *block_phase,
                       COLOR *line_buffer, uint32_t *lines_sum) {
   // not scaled?
   if (scale_down == 1) {
      uint32_t line_width = *x > LCD_WIDTH ? LCD_WIDTH : *x;
      int32_t display_y = y + (int32_t)y_display_offset;
      if (
         display_y >= 0 &&
         display_y < LCD_HEIGHT
      ) {
         GUI_WriteLine((Coordinate){(POINT)0, (POINT)display_y},
                       (LENGTH)line_width, line_buffer);
      }
      // clear buffer
      for (uint32_t i = 0; i < line_width; i++) {
         line_buffer[i] = 0;
      }
   }
   // scaled down?
   else {
      uint32_t x_relative = *x - x_display_offset;
      uint32_t x_remainder = *block_phase;
      if (x_remainder) {
         block_finish(block_sum, x_display_offset,
                      num_div_scale_down(x_relative - x_remainder,
                                         scale_down_multiplier),
                      x_remainder, scale_down, scale_down_multiplier,
                      lines_sum);
      }

      int32_t line_y = y + (int32_t)line_first_rest;
      if (
         force_draw ||
         !y ||
         !(line_y % (int32_t)scale_down)
      ) {
         int32_t scaled_y = line_y >= 0
            ? (int32_t)num_div_scale_down((uint32_t)line_y,
                                          scale_down_multiplier)
            : -(int32_t)num_div_scale_down(
                 (uint32_t)(-line_y + (int32_t)scale_down - 1),
                 scale_down_multiplier);
         int32_t display_y = scaled_y + (int32_t)y_display_offset;
         uint32_t line_width =
            x_display_offset +
            num_div_scale_down(x_relative + scale_down - 1U,
                               scale_down_multiplier);
         if (line_width > LCD_WIDTH) {
            line_width = LCD_WIDTH;
         }
         if (
            display_y >= 0 &&
            display_y < LCD_HEIGHT
         ) {
            for (uint32_t i = 0; i < line_width; i++) {
               uint32_t sum = lines_sum[i];
               uint32_t r =
                   num_div_scale_down(sum >> 22, scale_down_multiplier);
               uint32_t g = num_div_scale_down((sum >> 10) & 0xfffU,
                                               scale_down_multiplier);
               uint32_t b =
                   num_div_scale_down(sum & 0x3ffU, scale_down_multiplier);
               line_buffer[i] = (COLOR)((r << 11) | (g << 5) | b);
            }
            GUI_WriteLine((Coordinate){(POINT)0, (POINT)display_y},
                          (LENGTH)line_width, line_buffer);
         }
         // clear buffer
         for (uint32_t i = 0; i < line_width; i++) {
            lines_sum[i] = 0;
         }
      }
   }
}

void bmp_draw(void) {
   const char *error = "unexpected end of file";
   bool was_eof = false;
   uint32_t width;
   uint32_t height;
   uint32_t pixel_data_offset;
   uint32_t color_table_length;

   // the following areas are overlapping as they are only used at a time each
   static union {
      COLOR color_table[MAX_COLOR_TABLE_SIZE];
      uint32_t color_table_32[MAX_COLOR_TABLE_SIZE];
   } color_table_storage = {0};
   static union {
      char lcd_print_buffer[LCD_WIDTH];
      COLOR line_buffer[LCD_WIDTH];
      uint32_t lines_sum[LCD_WIDTH];
   } line_storage = {0};
   COLOR *color_table = color_table_storage.color_table;
   uint32_t *color_table_32 = color_table_storage.color_table_32;
   char *lcd_print_buffer = line_storage.lcd_print_buffer;
   COLOR *line_buffer = line_storage.line_buffer;
   uint32_t *lines_sum = line_storage.lines_sum;
   const size_t LCD_PRINT_BUFFER_SIZE = sizeof(line_storage.lcd_print_buffer);

   static BITMAPFILEHEADER file_header;
   static BITMAPINFOHEADER info_header;

   // read+check headers
   const char *header_error =
       header_parse(&file_header, &info_header, lcd_print_buffer,
                  LCD_PRINT_BUFFER_SIZE);
   if (header_error != NULL) {
      error = header_error;
      goto error;
   }

   width = (uint32_t)info_header.biWidth;
   height = (uint32_t)info_header.biHeight;
   pixel_data_offset = file_header.bfOffBits;
   color_table_length = info_header.biClrUsed;
   if (!color_table_length) {
      color_table_length = MAX_COLOR_TABLE_SIZE;
   }

   // scale down if image larger than display
   uint32_t scale_down = 1;
   {
      uint32_t width_scale = (width + LCD_WIDTH - 1U) / LCD_WIDTH;
      if (width_scale > scale_down) {
         scale_down = width_scale;
      }
      uint32_t height_scale = (height + LCD_HEIGHT - 1U) / LCD_HEIGHT;
      if (height_scale > scale_down) {
         scale_down = height_scale;
      }
   }
   uint32_t scale_down_multiplier =
      ((UINT32_C(1) << SCALE_DOWN_SHIFT) + scale_down - 1U) / scale_down;
   snprintf(lcd_print_buffer, LCD_PRINT_BUFFER_SIZE, "Scale down: %" PRIu32,
            scale_down);
   lcdPrintlnS(lcd_print_buffer);

   // IDEA: make scale_down changeable

   // present header data and wait for s5
   wait_for_s_i(BUTTON_S5);
   GUI_clear(BLACK);
   for (uint32_t i = 0; i < LCD_WIDTH; i++) {
      if (scale_down > 1) {
         lines_sum[i] = 0;
      }
      else {
         line_buffer[i] = 0;
      }
   }

   // calculate offsets and line first rest, based on size and scale
   uint32_t output_width =
      num_div_scale_down(width + scale_down - 1U, scale_down_multiplier);
   uint32_t output_height =
      num_div_scale_down(height + scale_down - 1U, scale_down_multiplier);
   uint32_t x_display_offset =
      output_width < LCD_WIDTH ? (LCD_WIDTH - output_width) / 2U : 0U;
   uint32_t y_display_offset =
      output_height < LCD_HEIGHT ? (LCD_HEIGHT - output_height) / 2U : 0U;
   uint32_t line_first_rest =
      (scale_down - (height % scale_down)) % scale_down;

   // parse color table
   for (uint32_t i = 0; i < color_table_length; i++) {
      uint8_t b = read_uint8(&was_eof);
      uint8_t g = read_uint8(&was_eof);
      uint8_t r = read_uint8(&was_eof);
      (void)read_uint8(&was_eof);
      if (was_eof) {
         goto error;
      }

      if (scale_down == 1) {
         color_table[i] = (COLOR)(((uint16_t)(r >> 3) << 11) |
                                  ((uint16_t)(g >> 2) << 5) | (b >> 3));
      }
      else {
         color_table_32[i] = ((uint32_t)(r >> 3) << 22) |
                             ((uint32_t)(g >> 2) << 10) | (b >> 3);
      }
   }

   {
      uint32_t position = 14 + 40 + (color_table_length * 4);
      if (pixel_data_offset < position) {
         error = "invalid pixel data offset";
         goto error;
      }
      while (position < pixel_data_offset) {
         (void)read_uint8(&was_eof);
         if (was_eof) {
            goto error;
         }
         position++;
      }
   }

   // draw pixel data
   uint32_t x = x_display_offset;
   int32_t y = (int32_t)height - 1;
   uint32_t block_sum = 0;
   uint32_t block_phase = 0;
   // ensure loop unswitching over scale_down == 1
   while (true) {
      uint8_t count = read_uint8(&was_eof);
      uint8_t value = read_uint8(&was_eof);
      if (was_eof) {
         goto error;
      }

      // encoded mode?
      if (count) {
         if (scale_down == 1) {
            COLOR color = color_table[value];
            for (uint8_t i = 0; i < count; i++) {
               if (x < LCD_WIDTH) {
                  line_buffer[x] = color;
               }
               x++;
            }
         } else {
            uint32_t color = color_table_32[value];
            for (uint8_t i = 0; i < count; i++) {
               pixel_set(x + 1U, color, x_display_offset, scale_down,
                         scale_down_multiplier, &block_phase, &block_sum,
                         lines_sum);
               x++;
            }
         }
      }
      // end of line?
      else if (value == 0) {
         line_finish(&x, y, line_first_rest, scale_down,
                    scale_down_multiplier, x_display_offset,
                    y_display_offset, false, &block_sum, &block_phase,
                    line_buffer, lines_sum);
         x = x_display_offset;
         block_phase = 0;
         y--;
      }
      // end of image?
      else if (value == 1) {
         line_finish(&x, y, line_first_rest, scale_down,
                    scale_down_multiplier, x_display_offset,
                    y_display_offset, true, &block_sum, &block_phase,
                    line_buffer, lines_sum);
         break;
      }
      // move position?
      else if (value == 2) {
         uint8_t x_step = read_uint8(&was_eof);
         uint8_t y_step = read_uint8(&was_eof);
         if (was_eof) {
            goto error;
         }
         if (y_step) {
            int32_t y_new = y - y_step;
            int32_t line_old = y + (int32_t)line_first_rest;
            int32_t line_new = y_new + (int32_t)line_first_rest;
            int32_t y_display_old =
                line_old >= 0
                   ? (int32_t)num_div_scale_down((uint32_t)line_old,
                                                 scale_down_multiplier)
                   : -(int32_t)num_div_scale_down(
                        (uint32_t)(-line_old + (int32_t)scale_down - 1),
                        scale_down_multiplier);
            int32_t y_display_new =
                line_new >= 0
                   ? (int32_t)num_div_scale_down((uint32_t)line_new,
                                                 scale_down_multiplier)
                   : -(int32_t)num_div_scale_down(
                        (uint32_t)(-line_new + (int32_t)scale_down - 1),
                        scale_down_multiplier);
            if (y_display_old != y_display_new) {
               line_finish(&x, y, line_first_rest, scale_down,
                          scale_down_multiplier, x_display_offset,
                          y_display_offset, true, &block_sum, &block_phase,
                          line_buffer, lines_sum);
            }
            y = y_new;
         }
         if (scale_down == 1) {
            x += x_step;
         }
         else {
            for (uint32_t i = 0; i < x_step; i++) {
               pixel_set(x + 1U, 0, x_display_offset, scale_down,
                         scale_down_multiplier, &block_phase, &block_sum,
                         lines_sum);
               x++;
            }
         }
      }
      // absolute mode?
      else {
         for (uint32_t i = 0; i < value; i++) {
            uint8_t index = read_uint8(&was_eof);
            if (was_eof) {
               goto error;
            }
            if (scale_down == 1) {
               if (x < LCD_WIDTH) {
                  line_buffer[x] = color_table[index];
               }
            }
            else {
               pixel_set(x + 1U, color_table_32[index], x_display_offset,
                         scale_down, scale_down_multiplier, &block_phase,
                         &block_sum, lines_sum);
            }
            x++;
         }
         // padding needed?
         if (value & 1) {
            (void)read_uint8(&was_eof);
            if (was_eof) {
               goto error;
            }
         }
      }
   }
   return;

error:
   snprintf(lcd_print_buffer, LCD_PRINT_BUFFER_SIZE, "ERROR: %s", error);
   lcdPrintlnS(lcd_print_buffer);
}
