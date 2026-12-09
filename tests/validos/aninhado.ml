program aninhado:
begin
  ;
  read(n);
  i = 0;
  while i < n do
  begin
    if i == 2 then
    begin
      write(i)
    end
    else
    begin
      j = 0;
      while j < i do
      begin
        j = j + 1;
      end
    end;
    i = i + 1;
  end;
end.
