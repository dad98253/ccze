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

#include "ccze-compat.h"

static void ccze_DXSpider_setup (void);
static void ccze_DXSpider_shutdown (void);
static int ccze_DXSpider_handle (const char *str, size_t length, char **rest);

static pcre2_code *reg_DXSpider_chan;
static pcre2_code *reg_DXSpider_chanerr;
static pcre2_code *reg_DXSpider_progress;

static char *
ccze_DXSpider_process_chan (pcre2_match_data *offsets)
{
  PCRE2_UCHAR *date = NULL, *direction = NULL, *mtype = NULL;
  PCRE2_UCHAR *connection = NULL, *message = NULL;
  PCRE2_SIZE len;
  char *toret;

  pcre2_substring_get_bynumber (offsets, 1, &date, &len);
  pcre2_substring_get_bynumber (offsets, 2, &direction, &len);
  pcre2_substring_get_bynumber (offsets, 3, &mtype, &len);
  pcre2_substring_get_bynumber (offsets, 4, &connection, &len);	/* call */
  pcre2_substring_get_bynumber (offsets, 5, &message, &len);

  ccze_addstr (CCZE_COLOR_DATE, (char *)date);
  ccze_space ();

  ccze_addstr (CCZE_COLOR_DEFAULT, "(");
  ccze_addstr (CCZE_COLOR_DXSCHAN, "chan");
  ccze_addstr (CCZE_COLOR_DEFAULT, ")");
  ccze_space ();

  if (strncmp ((char *)mtype, "I", 1) == 0) {
    ccze_addstr (CCZE_COLOR_DXSCHANDIRLEFT, (char *)direction);
    ccze_space ();
    ccze_addstr (CCZE_COLOR_DXSCHANDIRLEFT, (char *)mtype);
    ccze_space ();
  } else if (strncmp ((char *)mtype, "D", 1) == 0) {
    ccze_addstr (CCZE_COLOR_DXSCHANDIRRIGHT, (char *)direction);
    ccze_space ();
    ccze_addstr (CCZE_COLOR_DXSCHANDIRRIGHT, (char *)mtype);
    ccze_space ();
  } else if (strncmp ((char *)mtype, "X", 1) == 0) {
    ccze_addstr (CCZE_COLOR_DXSCHANDIRX, (char *)direction);
    ccze_space ();
    ccze_addstr (CCZE_COLOR_DXSCHANDIRX, (char *)mtype);
    ccze_space ();
  } else {
    ccze_addstr (CCZE_COLOR_DEFAULT, (char *)direction);
    ccze_space ();
    ccze_addstr (CCZE_COLOR_DEFAULT, (char *)mtype);
    ccze_space ();
  }
  ccze_addstr (CCZE_COLOR_DXSCHANNAME, (char *)connection);
  ccze_space ();

  toret = strdup ((char *)message);

  pcre2_substring_free (date);
  pcre2_substring_free (direction);
  pcre2_substring_free (mtype);
  pcre2_substring_free (connection);
  pcre2_substring_free (message);
  return toret;
}

static char *
ccze_DXSpider_process_chanerr (pcre2_match_data *offsets)
{
  PCRE2_UCHAR *date = NULL, *errortype = NULL, *message = NULL;
  PCRE2_SIZE len;
  char *toret;

  pcre2_substring_get_bynumber (offsets, 1, &date, &len);
  pcre2_substring_get_bynumber (offsets, 2, &errortype, &len);
  pcre2_substring_get_bynumber (offsets, 3, &message, &len);

  ccze_addstr (CCZE_COLOR_DATE, (char *)date);
  ccze_space ();

  ccze_addstr (CCZE_COLOR_DEFAULT, "(");
  ccze_addstr (CCZE_COLOR_DXSCHANERROR, "chanerr");
  ccze_addstr (CCZE_COLOR_DEFAULT, ")");
  ccze_space ();

  ccze_addstr (CCZE_COLOR_DXSCHANERRORTYPE, (char *)errortype);
  ccze_addstr (CCZE_COLOR_DEFAULT, ":");
  ccze_space ();

  toret = strdup ((char *)message);

  pcre2_substring_free (date);
  pcre2_substring_free (errortype);
  pcre2_substring_free (message);

  return toret;
}

static char *
ccze_DXSpider_process_progress (pcre2_match_data *offsets)
{
  PCRE2_UCHAR *date   = NULL, *errortype = NULL;
  PCRE2_UCHAR *dxcall = NULL, *freq      = NULL, *time  = NULL, *spotter = NULL;
  PCRE2_UCHAR *node   = NULL, *comment   = NULL, *route = NULL;
  PCRE2_SIZE len;
  char *toret = NULL;

  pcre2_substring_get_bynumber (offsets, 1, &date, &len);
  pcre2_substring_get_bynumber (offsets, 2, &errortype, &len); /* SPOT */
  pcre2_substring_get_bynumber (offsets, 3, &dxcall, &len);    /* call */
  pcre2_substring_get_bynumber (offsets, 4, &freq, &len);      /* freq */
  pcre2_substring_get_bynumber (offsets, 5, &time, &len);      /* time */
  pcre2_substring_get_bynumber (offsets, 6, &spotter, &len);   /* spotter */
  pcre2_substring_get_bynumber (offsets, 7, &node, &len);      /* node */
  pcre2_substring_get_bynumber (offsets, 8, &comment, &len);   /* comment */
  pcre2_substring_get_bynumber (offsets, 9, &route, &len);     /* route */

  ccze_addstr (CCZE_COLOR_DATE, (char *)date);
  ccze_space ();

  ccze_addstr (CCZE_COLOR_DEFAULT, "(");
  ccze_addstr (CCZE_COLOR_DXSPROGRESS, "progress");
  ccze_addstr (CCZE_COLOR_DEFAULT, ")");
  ccze_space ();

  ccze_addstr (CCZE_COLOR_DXSPROGRESSTYPE, (char *)errortype);
  ccze_addstr (CCZE_COLOR_DXSPROGRESSTYPE, ":");
  ccze_space ();

  ccze_addstr (CCZE_COLOR_DXSDXCALL, (char *)dxcall);
  ccze_space ();
  ccze_addstr (CCZE_COLOR_DEFAULT, "on");
  ccze_space ();

  ccze_addstr (CCZE_COLOR_DXSDXFREQUENCY, (char *)freq);
  ccze_space ();
  ccze_addstr (CCZE_COLOR_DEFAULT, "@");
  ccze_space ();

  ccze_addstr (CCZE_COLOR_DATE, (char *)time);
  ccze_space ();
  ccze_addstr (CCZE_COLOR_DEFAULT, "by");
  ccze_space ();

  ccze_addstr (CCZE_COLOR_DXSDXSPOTTER, (char *)spotter);
  ccze_addstr (CCZE_COLOR_DEFAULT, "@");

  ccze_addstr (CCZE_COLOR_DXSNODE, (char *)node);
  ccze_space ();

  ccze_addstr (CCZE_COLOR_DEFAULT, "'");
  ccze_addstr (CCZE_COLOR_DXSDXCOMMENT, (char *)comment);
  ccze_addstr (CCZE_COLOR_DEFAULT, "'");
  ccze_space ();

  ccze_addstr (CCZE_COLOR_DEFAULT, "route:");
  ccze_space ();
  ccze_addstr (CCZE_COLOR_DXSDXROUTE, (char *)route);

  pcre2_substring_free (date);
  pcre2_substring_free (dxcall);
  pcre2_substring_free (errortype);
  pcre2_substring_free (freq);
  pcre2_substring_free (time);
  pcre2_substring_free (spotter);
  pcre2_substring_free (node);
  pcre2_substring_free (comment);
  pcre2_substring_free (route);

  toret = strdup ("");
  return toret;
}

static void
ccze_DXSpider_setup (void)
{
  int error;
  size_t errptr;

  reg_DXSpider_chan = pcre2_compile ((PCRE2_SPTR)"^(\\d{1,2}:\\d\\d:\\d\\d)"
			     "\\s\\(chan\\)\\s(->|<-)\\s([IDX])\\s(\\S+)\\s(.*)$",
			     PCRE2_ZERO_TERMINATED, 0, &error, &errptr, NULL);

  reg_DXSpider_chanerr = pcre2_compile ((PCRE2_SPTR)"^(\\d{1,2}:\\d\\d:\\d\\d)"
			     "\\s\\(chanerr\\)\\s(.*):\\s(.*)$",
			     PCRE2_ZERO_TERMINATED, 0, &error, &errptr, NULL);

  reg_DXSpider_progress = pcre2_compile ((PCRE2_SPTR)"^(\\d{1,2}:\\d\\d:\\d\\d)"
			     "\\s\\(progress\\)\\s(\\S+):\\s(\\S+)\\son\\s(\\S+)"
			     "\\s@\\s(\\S+)\\sby\\s(\\S+)@(\\S+)\\s'(.*?)'\\sroute:\\s(\\S+)$",
			     PCRE2_ZERO_TERMINATED, 0, &error, &errptr, NULL);
}

static void
ccze_DXSpider_shutdown (void)
{
  pcre2_code_free (reg_DXSpider_chan);
  pcre2_code_free (reg_DXSpider_chanerr);
  pcre2_code_free (reg_DXSpider_progress);
}

static int
ccze_DXSpider_handle (const char *str, size_t length, char **rest)
{
  pcre2_match_data *offsets;

  offsets = pcre2_match_data_create (99, NULL);

  if (pcre2_match (reg_DXSpider_chan, (PCRE2_SPTR)str, length,
		   0, 0, offsets, NULL) >= 0)
    {
      *rest = ccze_DXSpider_process_chan (offsets);
      pcre2_match_data_free (offsets);
      return 1;
    }

  if (pcre2_match (reg_DXSpider_chanerr, (PCRE2_SPTR)str, length,
		   0, 0, offsets, NULL) >= 0)
    {
      *rest = ccze_DXSpider_process_chanerr (offsets);
      pcre2_match_data_free (offsets);
      return 1;
    }

  if (pcre2_match (reg_DXSpider_progress, (PCRE2_SPTR)str, length,
		   0, 0, offsets, NULL) >= 0)
    {
      *rest = ccze_DXSpider_process_progress (offsets);
      pcre2_match_data_free (offsets);
      return 1;
    }

  pcre2_match_data_free (offsets);
  return 0;
}

CCZE_DEFINE_PLUGIN (DXSpider, FULL, "Coloriser for DXSpider debug logs.");

