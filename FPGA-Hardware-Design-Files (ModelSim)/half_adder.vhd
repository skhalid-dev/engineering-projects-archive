-- Including the IEEE standard logic package for using std_logic types and operations.
library IEEE;
use IEEE.STD_LOGIC_1164.ALL;

-- Entity declaration for the half adder
-- Half Adder: adds two 1-bit binary inputs A and B
-- Outputs: Sum_HA (sum bit), Cout_HA (carry-out)
entity half_adder is
    Port (
        A, B: in  STD_LOGIC;   -- Input bits A and B
        Sum_HA, Cout_HA  : out STD_LOGIC  -- Sum and carry output
   	 );
end half_adder;

-- Logic implementation for half adder
architecture half_adder_arch of half_adder is
    begin
        Sum_HA  <= A xor B;  
        Cout_HA <= A and B;
end half_adder_arch;


