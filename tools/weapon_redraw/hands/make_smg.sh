#!/bin/bash
# The 12 SMG empty-hand class files (docs/smg-empty-hand-animations-plan.md):
# every body takes the s_merc reference (s_p_brth: the big male and female
# references hold the pistol in rows where the search took the belt), the
# weapon grips from the hand points files here (corrected after review).
cd "$(dirname "$0")/.."
O=${1:-out/smg_add}
for b in s m f; do for a in n_crch n_walk n_run n_swat; do
  python -I -B make_class_file.py --anim ${b}_merc/${b}_$a.sti --weapon weapons/smg_example.json \
      --add-weapon s_merc/s_p_brth.sti --hands hands/${b}_${a}_smg.hands.json \
      --name $O/anims/${b}_merc/${b}_${a}_smg.png --preview $O/preview --frame 5 | grep -v '^warning'
done; done
