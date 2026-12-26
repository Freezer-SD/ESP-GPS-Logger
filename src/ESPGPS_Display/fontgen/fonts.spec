# Font sets of ESPGPS_Display: one complete set per panel resolution.
#
#   <set>  <family>  <cap>  <charset>
#
#   set      panel resolution: 213 = 2.13" (250 x 122), 266 = 2.66" (296 x 152);
#            a set becomes ui::fontsets::k<set>, and a firmware build links only
#            the set of its own panel
#   family   bold | regular | mono | wide  (FreeSansBold, FreeSans, FreeMonoBold,
#            DejaVu Sans Bold for the speed digits)
#   cap      digit height in pixels (max 127)
#   charset  text (ASCII) | digits (-./0-9:) | caps (A-Z)
#   large    optional: left out of the set when SMALL_FONTSET is defined (Definitions.h,
#            the bin for the small partition); a text then gets the next smaller size
#
# Each set lists only the sizes its panel uses: the PC renderer (native_render in
# the ESPGPS_Display library, "usage") renders all 104 screens with several
# speeds and reports the fonts it picked. Sizes no screen picks are left out to
# save flash; a text that would have used one gets the next smaller size.
#
# After a change run:  python3 fontgen/generate_fonts.py          (fonts + sets)
#                  or:  python3 fontgen/generate_fonts.py --sets-only
#                       (only the set and header files; no Pillow/TTF needed,
#                        all fonts must already exist in fonts/)

# 2.13" (250 x 122): the reference design.
213  bold     7  text
213  bold     9  text
213  bold    11  text
213  bold    12  text
213  bold    13  text
213  bold    14  text
213  bold    15  text
213  bold    16  text
213  bold    17  text
213  bold    19  text
213  bold    22  text
213  bold    24  text
213  bold    25  text
213  bold    29  text
213  bold    35  text
213  wide    63  digits
213  wide    73  digits
213  bold    80  digits
213  bold   108  digits
213  bold   114  digits  large
213  bold   120  digits  large
213  regular  7  text
213  mono    14  text

# 2.66" (296 x 152): the 2.13" design scaled by about 1.18.
266  bold     7  text
266  bold     9  text
266  bold    12  text
266  bold    13  text
266  bold    14  text
266  bold    15  text
266  bold    16  text
266  bold    17  text
266  bold    19  text
266  bold    21  text
266  bold    22  text
266  bold    26  text
266  bold    29  text
266  bold    32  text
266  bold    35  text
266  wide    73  digits
266  wide    90  digits
266  bold    41  digits
266  bold    80  digits
266  bold   108  digits
266  bold   120  digits
266  bold   132  digits
266  bold   140  digits
266  regular  7  text
266  mono    14  text
266  mono    19  text
