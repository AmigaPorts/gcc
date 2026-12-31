// AmigaLabs/adtools issues 62 and 64.  Inserting the interface argument
// must not affect a subsequent call or a by-value argument.
// { dg-do compile }

struct Interface
{
  int (*method) (Interface *, int, ...) __attribute__ ((libcall));
};

struct Key { unsigned id; };
extern int consume (Key);

int
first (Interface *iface, Key key)
{
  iface->method (1, 2, 0);
  return consume (key);
}

int
second (Interface *iface)
{
  return iface->method (1, 2, 0);
}
