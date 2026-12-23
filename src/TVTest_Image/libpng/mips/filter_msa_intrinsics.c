/*
 * Portable C replacements for the former MIPS assembly PNG row filters.
 * Output matches the PNG specification filters used by the generic decoder.
 */
#include "../pngpriv.h"

#ifdef PNG_READ_SUPPORTED

static int png_paeth_predictor(int a, int b, int c)
{
   int p = a + b - c;
   int pa = p > a ? p - a : a - p;
   int pb = p > b ? p - b : b - p;
   int pc = p > c ? p - c : c - p;
   if (pa <= pb && pa <= pc)
      return a;
   if (pb <= pc)
      return b;
   return c;
}

static void png_filter_up(png_row_infop row_info, png_bytep row, png_const_bytep prev_row)
{
   png_uint_32 i;
   for (i = 0; i < row_info->rowbytes; i++)
      row[i] = (png_byte)(row[i] + prev_row[i]);
}

static void png_filter_sub(png_row_infop row_info, png_bytep row, int bpp)
{
   png_uint_32 i;
   for (i = (png_uint_32)bpp; i < row_info->rowbytes; i++)
      row[i] = (png_byte)(row[i] + row[i - bpp]);
}

static void png_filter_avg(png_row_infop row_info, png_bytep row, png_const_bytep prev_row, int bpp)
{
   png_uint_32 i;
   for (i = 0; i < (png_uint_32)bpp; i++)
      row[i] = (png_byte)(row[i] + (prev_row[i] >> 1));
   for (; i < row_info->rowbytes; i++)
      row[i] = (png_byte)(row[i] + ((row[i - bpp] + prev_row[i]) >> 1));
}

static void png_filter_paeth(png_row_infop row_info, png_bytep row, png_const_bytep prev_row, int bpp)
{
   png_uint_32 i;
   for (i = 0; i < (png_uint_32)bpp; i++)
      row[i] = (png_byte)(row[i] + prev_row[i]);
   for (; i < row_info->rowbytes; i++)
      row[i] = (png_byte)(row[i] + png_paeth_predictor(row[i - bpp], prev_row[i], prev_row[i - bpp]));
}

void png_read_filter_row_up_msa(png_row_infop row_info, png_bytep row, png_const_bytep prev_row)
{
   png_filter_up(row_info, row, prev_row);
}

void png_read_filter_row_sub3_msa(png_row_infop row_info, png_bytep row, png_const_bytep prev_row)
{
   (void)prev_row;
   png_filter_sub(row_info, row, 3);
}

void png_read_filter_row_sub4_msa(png_row_infop row_info, png_bytep row, png_const_bytep prev_row)
{
   (void)prev_row;
   png_filter_sub(row_info, row, 4);
}

void png_read_filter_row_avg3_msa(png_row_infop row_info, png_bytep row, png_const_bytep prev_row)
{
   png_filter_avg(row_info, row, prev_row, 3);
}

void png_read_filter_row_avg4_msa(png_row_infop row_info, png_bytep row, png_const_bytep prev_row)
{
   png_filter_avg(row_info, row, prev_row, 4);
}

void png_read_filter_row_paeth3_msa(png_row_infop row_info, png_bytep row, png_const_bytep prev_row)
{
   png_filter_paeth(row_info, row, prev_row, 3);
}

void png_read_filter_row_paeth4_msa(png_row_infop row_info, png_bytep row, png_const_bytep prev_row)
{
   png_filter_paeth(row_info, row, prev_row, 4);
}

#endif /* PNG_READ_SUPPORTED */
