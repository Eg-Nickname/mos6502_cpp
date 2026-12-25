## RMW Block
Rotate and shift instructions share pattern with collumn bits:
ASL 0 0
ROL 0 1
LSR 1 0
ROR 1 1

Where first bit marks direction 0 left 1 right and second bits marks wheter carry bit is shifted int position 0.

<!-- TODO matchin on row and collumn instruction switch to using specific opcode directyly, note the convention in README at the end -->

Page crossed is just msb differing....

Refactor code for calculating addres to function that ensures the additional cycle for page crossing... 

Could abstract and reduce code for CPY CPX and CMP 