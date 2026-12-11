 ; frexp for the stack space (ADDRSPACE.md): ACK's version reads its parameters
 ; with lal+loi, which is a load from the data space, and the parameters are in
 ; the stack space. Here the locals are loaded with lol.
 mes 2,2,2
 exp $frexp
 pro $frexp,0
 mes 9,10,8
 lol 6
 lol 4
 lol 2
 lol 0
 fef 8
 lol 8
 sti 2
 ret 8
 end
