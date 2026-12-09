program fibonacci:
begin
  read(n);
  a = 0;
  b = 1;
  i = 0;
  while i < n do
  begin
    t = a + b;
    a = b;
    b = t;
    i = i + 1
  end;
  write(a)
end.
