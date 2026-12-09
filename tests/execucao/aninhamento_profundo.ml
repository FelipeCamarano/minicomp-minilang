program aninhamento:
begin
  i = 0;
  total = 0;
  while i < 3 do
  begin
    j = 0;
    while j < 3 do
    begin
      if i == j then total = total + 10
      else
      begin
        if i < j then total = total + 1
        else total = total + 100
      end;
      j = j + 1
    end;
    i = i + 1
  end;
  write(total)
end.
