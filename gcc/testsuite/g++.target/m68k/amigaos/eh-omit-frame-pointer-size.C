// A function that is optimized for size keeps the frame pointer when a
// call that can throw has arguments on the stack: without the frame
// pointer each push and pop needs an entry in the unwind tables, which
// is larger than the link and unlk.
// { dg-do compile }
// { dg-options "-Os -fomit-frame-pointer" }
// { dg-final { scan-assembler "\tlink" } }

#include "eh-omit-frame-pointer.C"
