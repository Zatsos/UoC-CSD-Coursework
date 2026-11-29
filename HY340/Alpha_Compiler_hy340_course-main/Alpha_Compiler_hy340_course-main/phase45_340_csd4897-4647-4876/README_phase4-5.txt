make 
./parser file.asc ( for making intermediate /target code)
./alpha_vm file.abc (for running binary files )

Code has no issues in general

Stack Size: 65,536 cells (AVM_STACK_SIZE)
├── Arguments Region:     100-199   (AVM_ARGUMENT_STACK_BASE)
├── Protected Region:     200-1999  (Stack overflow protection)
├── Global Variables:     12000-14999 (AVM_GLOBAL_STACK_BASE)
├── Environment Stack:    15000+    (AVM_ENVIRONMENT_STACK_BASE)
└── Local Variables:      Dynamic allocation from top

Frame[0]: Number of actual arguments (AVM_NUMACTUALS_OFFSET)
Frame[1]: Saved program counter (AVM_SAVEDPC_OFFSET)  
Frame[2]: Saved top pointer (AVM_SAVEDTOP_OFFSET)
Frame[3]: Saved topsp pointer (AVM_SAVEDTOPSP_OFFSET)

Library Functions
- `print()` - Output formatting
- `typeof()` - Type inspection
- `totalarguments()` / `argument()` - Variadic function support
- `objectcopy()` / `objecttotalmembers()` / `objectmemberkeys()` - Table manipulation
- `strtonum()` - String to number conversion
- `input()` - User input
- `sqrt()` / `cos()` / `sin()` - Mathematical functions

The parser/vm was ran at DIA 