make
./parser test.alpha

No issues with the output as far as we know




(note)

------------     Scope #0     ------------    
"print" [library function] (line: 0) (scope 0)
... 
"strtonum" [library function] (line: 0) (scope 0)
--------------------------------------------
...
------------     Scope #1     ------------


this line separates library fuinctions and the rest of the symtable
in scope 0