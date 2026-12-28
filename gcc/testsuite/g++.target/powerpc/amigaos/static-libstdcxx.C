// With no -use-dynld the whole executable is already static.  Switching
// back to dynamic linking after libstdc++ loses the local libgcc helpers.
// { dg-do link }
// { dg-options "-Os -static-libstdc++" }

#include "eh-run.C"
