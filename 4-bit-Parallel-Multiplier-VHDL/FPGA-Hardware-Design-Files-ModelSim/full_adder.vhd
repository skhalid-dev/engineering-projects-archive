-- Including the IEEE standard logic package for using std_logic types and operations.
library IEEE;
use IEEE.STD_LOGIC_1164.ALL;

-- Entity declaration for the full adder
-- 1-bit Full Adder: adds inputs C and D with carry-in (Cin)
-- Outputs: Sum and carry-out (Cout)
entity full_adder is
    Port (
        C, D, Cin: in  STD_LOGIC; -- Input bits C, D, and carry-in Cin
        Sum, Cout  : out STD_LOGIC -- Sum and carry-out output
   	 );
end full_adder;

-- Full adder logic implementation
architecture full_adder_arch of full_adder is
    begin
        Sum  <= C xor D xor Cin;      
        Cout <= (C and D) OR ((C xor D) and Cin);
end full_adder_arch;

