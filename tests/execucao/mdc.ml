program mdc:
begin
  read(a);
  read(b);
  while 0 < b do
  begin
    r = a - a / b * b;
    a = b;
    b = r
  end;
  write(a)
end.
