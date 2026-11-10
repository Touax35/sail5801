/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* Headless main for src/sail/list.sail: prints one CSV line for each
   opcode and exits. No SDL. */

int model_main(int argc, char *argv[]);

int main(int argc, char *argv[])
{
  return model_main(argc, argv);
}
