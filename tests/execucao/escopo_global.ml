program escopo_global:
begin
  if 1 < 2 then
  begin
    x = 5;
    while x < 7 do x = x + 1
  end;
  write(x)
end.
