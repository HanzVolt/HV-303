# Random acid pattern generator (tb303_seq.c `tb_generate`)

The generator writes a pattern in the 303's own form (a TIME row plus a PITCH list with accent and slide) from a seed and 8 settings: scale, root, density, octaves, accents, slides, ties, and length.

1. **Time row.** Step 1 is always a NOTE. Every other step is a NOTE with probability `density`. That probability is raised on the 8th-note grid (even steps: d + (100−d)/3) and lowered to 2/3 on the last 16th of each beat. A step that is not a NOTE becomes a TIE (only right after a NOTE or TIE, at most 2 in a row, probability `ties`) or else a REST. There are never more than 3 silent steps in a row.
2. **Pitches.** Each note is drawn from the chosen scale over the root:
   - The root has weight 6, the fifth weight 3, the seventh/top degree weight 1, and every degree another weight 1.
   - Octave up has probability `octaves`; after a root note it is ×1.5 (the classic octave jump). Octave down has probability `octaves`/3.
   - Scales: MIN PENT, MINOR, PHRYGIAN, DORIAN, BLUES, and ACID (root, b2, b3, 5, b7).
3. **Phrase.** With 50 % probability the second half repeats the first half's pitches with 1–2 notes re-rolled (call and answer).
4. **Accents.** Probability `accents` per note: ×1.5 on the beat, ×0.5 on the 2nd 16th, never 3 in a row.
5. **Slides.** Probability `slides` per note: ×2 when the next note is in another octave (the squelchy octave slide). Never on a note followed by a REST, where it would do nothing. Never 3 in a row.
6. **PRNG.** xorshift32. The same seed and settings always give the same pattern. Pressing SEL on a GENERATOR page makes a new seed (an LCG step plus the millisecond clock).

Host check (`renders/dsp/test_tb303.log`): 4 patterns, all starting with a NOTE and having ≥ 6 notes, with 16 accents and 7 slides between them. They render without clipping (`renders/dsp/acid_generated_4patterns.wav`).
