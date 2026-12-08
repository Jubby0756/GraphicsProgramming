Week 9 solution: compute shaders (the update loop moves onto the GPU)

Build: open Lab1.sln, pick Debug or Release (Win32), build and run.
Release is the one to measure with. Debug is fine for stepping through.
Run from Visual Studio, or run Lab1.exe from the Lab1 folder: the shaders
and meshes are loaded as ..\res\... relative to that folder.

Modes (number keys):
  1  CPU update: last week's loop builds every matrix, then uploads them
  2  compute update: move.comp moves and bounces every ball and writes its
     matrix on the GPU. Positions and velocities are uploaded once

Other keys:
  up / down   object count, times or divided by 10 (100 to 1,000,000)

Every 60 frames the console prints the timing line: mode, object count,
then update (CPU time making the per-object data), submit (CPU time to
issue the draw), compute (GPU time of the dispatch, about 0 in mode 1),
draw (GPU time of the draw) and frame.
Command line: Lab1.exe --bench [count] runs each mode for a few seconds,
prints its line, and quits.

This project is the module's old starter with the Week 7, 8 and 9 work on
top. The Week 9 lab's main tasks are mode 2 and the numbers. The lab's
terrain extension is not in this solution.
