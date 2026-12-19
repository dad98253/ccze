/* -*- mode: c; c-file-style: "gnu" -*-
 * mod_DXSpiderPCxx.c -- DXSpiderPCxx-based on related colorizers for CCZE
 * Copyright (C) 2002, 2003 Gergely Nagy <algernon@bonehunter.rulez.org>
 * Modifications to incorporate DXSpider filtering:
 * Copyright (C) 2023 John Kuras <w7og@yahoo.com>
 *
 * This file is part of ccze.
 *
 * ccze is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * ccze is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public
 * License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 *
 * The modifications to this file made by John Kuras are licensed without
 * hinderance. I.e., do what you want with them.
 */

#include <ccze.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "ccze-compat.h"

static void ccze_DXSpiderPCxx_setup (void);
static void ccze_DXSpiderPCxx_shutdown (void);
static int ccze_DXSpiderPCxx_handle (const char *str, size_t length, char **rest);

static pcre2_code *reg_DXSpiderPCxx;

static int
isNumber_dx (const char *text)
{
  size_t j = strlen (text);
  while (j--)
    {
      if (isdigit ((unsigned char)text[j]))
        continue;
      if (text[j] == '.')
        continue;
      return 0;
    }
  return 1;
}

static char *
ccze_DXSpiderPCxx_process (pcre2_match_data *offsets)
{
  char *word = NULL, *toret = NULL, *msg2 = NULL;
  PCRE2_UCHAR *num = NULL, *msg = NULL, *hops = NULL, *send = NULL;
  PCRE2_SIZE len;

  pcre2_substring_get_bynumber (offsets, 1, &num, &len);
  pcre2_substring_get_bynumber (offsets, 2, &msg, &len);
  pcre2_substring_get_bynumber (offsets, 3, &hops, &len);
  pcre2_substring_get_bynumber (offsets, 4, &send, &len);

  if (num[0] == '9')
    {
      ccze_addstr (CCZE_COLOR_DXSPC9XNUM, "PC");
      ccze_addstr (CCZE_COLOR_DXSPC9XNUM, (char *)num);
    }
  else
    {
      ccze_addstr (CCZE_COLOR_DXSPCNUM, "PC");
      ccze_addstr (CCZE_COLOR_DXSPCNUM, (char *)num);
    }

  msg2 = xstrdup ((char *)msg);
  word = xstrdup (ccze_strbrk (msg2, '^'));
  do
    {
      if (word != NULL)
        {
          ccze_addstr (CCZE_COLOR_DXSPCDELIM, "^");
          if (isNumber_dx (word))
            {
              ccze_addstr (CCZE_COLOR_DXSPCMESSAGENUMS, word);
            }
          else
            {
              ccze_addstr (CCZE_COLOR_DXSPCMESSAGEWORDS, word);
            }
          free (word);
          word = NULL;
        }
      else
        {
          ccze_addstr (CCZE_COLOR_DXSPCDELIM, "^");
        }
    }
  while ((word = xstrdup (ccze_strbrk (NULL, '^'))) != NULL);

  if (word != NULL)
    free (word);
  free (msg2);

  ccze_addstr (CCZE_COLOR_DXSPCDELIM, "^");
  ccze_addstr (CCZE_COLOR_DXSPCHOPS, "H");
  ccze_addstr (CCZE_COLOR_DXSPCHOPS, (char *)hops);
  ccze_addstr (CCZE_COLOR_DXSPCDELIM, "^");

  if (send != NULL)
    toret = xstrdup ((char *)send);

  pcre2_substring_free (num);
  pcre2_substring_free (msg);
  pcre2_substring_free (hops);
  pcre2_substring_free (send);

  return toret;
}

static void
ccze_DXSpiderPCxx_setup (void)
{
  int error;
  size_t errptr;

  reg_DXSpiderPCxx = pcre2_compile
    ((PCRE2_SPTR)"^PC(\\d{2})\\^(.*?)\\^H(\\d{2})\\^(\\S*)",
     PCRE2_ZERO_TERMINATED, 0, &error, &errptr, NULL);
}

static void
ccze_DXSpiderPCxx_shutdown (void)
{
  pcre2_code_free (reg_DXSpiderPCxx);
}

static int
ccze_DXSpiderPCxx_handle (const char *str, size_t length, char **rest)
{
  pcre2_match_data *offsets;

  offsets = pcre2_match_data_create (99, NULL);

  if (pcre2_match (reg_DXSpiderPCxx, (PCRE2_SPTR)str, length,
                   0, 0, offsets, NULL) >= 0)
    {
      char *tmp = ccze_DXSpiderPCxx_process (offsets);
      if (rest)
        *rest = tmp;
      else
        free (tmp);
      pcre2_match_data_free (offsets);
      return 1;
    }

  pcre2_match_data_free (offsets);
  return 0;
}

CCZE_DEFINE_PLUGIN (DXSpiderPCxx, PARTIAL, "Coloriser DXSpider PCxx messages.");

