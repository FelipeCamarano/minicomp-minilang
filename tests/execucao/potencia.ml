program potencia:
begin
  read(b);
  read(e);
  r = 1;
  while e > 0 do
  begin
    r = r * b;
    e = e - 1
  end;
  write(r)
end.
