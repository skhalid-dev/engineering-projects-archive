-- Importing standard logic and arithmetic libraries
library ieee;
use ieee.std_logic_1164.all; -- Enables use of std_logic and std_logic_vector types
use ieee.numeric_std.all;    -- Enables arithmetic operations on unsigned/signed vectors

-- Entity declaration for the multiplier
-- Inputs: 4-bit binary number (a0?a3)
-- Outputs: Two 7-segment display encodings (tens and ones)
entity multiplier is
port (a0, a1, a2, a3: in std_logic;  --4 bit binary user input
      seg_display_1, seg_display_2 : out std_logic_vector(6 downto 0)  --7 segment display outputs
    );
end multiplier;

architecture multiplier_arch of multiplier is

-- Component declarations for reusing in multiplier circuit implementation

component half_adder is
-- Half adder: adds 2 bits, gives sum and carry
port (A, B: in  STD_LOGIC;
        Sum_HA, Cout_HA  : out STD_LOGIC
   	 );
end component;

component full_adder is
-- Full adder: adds 3 bits (incl. carry), outputs sum and carry
    Port (
        C, D, Cin: in  STD_LOGIC; -- Input bits C, D, and carry-in Cin
        Sum, Cout  : out STD_LOGIC -- Sum and carry-out output
   	 );
end component;

component BCD_to_decimal is
-- Converts 4-bit BCD to 7-segment display output
port (
        bcd : in std_logic_vector(3 downto 0);  --BCD input
        segment7 : out std_logic_vector(6 downto 0)  -- 7 bit decoded output.
    );
end component;

-- Intermediate carry signals between half and full adder stages
signal Cin1, Cin2, Cin3, Cin4: std_logic;

-- Partial product/output bits from adder chain
signal p0, p1, p2, p3, p4, p5, p6, p7: std_logic;

-- 8-bit binary result of multiplication concatenated from the partial output bits later
signal P: std_logic_vector(7 downto 0);

-- BCD equivalents of decimal digits for display
signal bcd1, bcd2 : std_logic_vector(3 downto 0);

-- Integer variables to hold decimal digits (tens and ones)
signal digit_1, digit_2: integer;

begin
-- Hardcoded Least Significant Bit (p0 = 0) and p1 assigned directly as a0
-- This is derived from the multiplication of 4 bit number with 0110 (6)
p0 <= '0';
p1 <= a0;

-- Chain of adders performing multiplication logic (6 × input)
HA_1: half_adder port map(a1,a0,p2,Cin1);  -- Adds a1 and a0 giving the partial product bit 
					    -- p2 and the first carry in
FA_1: full_adder port map(a2, a1, Cin1, p3, Cin2); -- Adds a2, a1, and Cin1(from the previous stage) 
						   --giving the partial product bit p3 and the second carry in
FA_2: full_adder port map(a3, a2, Cin2, p4, Cin3);  -- Adds a3, a2, and Cin2(from the previous stage) 
						    --giving the partial product bit p4 and the third carry in
HA_2: half_adder port map(a3,Cin3,p5,Cin4);  -- Adds a3 and Cin3 giving the partial product bit p5 and the fourth carry in

-- Final product bits
p6 <= Cin4; -- The partial product bit p6 is simply the final carry bit from last adder
p7 <= '0'; -- Most significant bit is hardcoded to 0 (since max value = 90 < 128)

-- Concatenate partial bits into full 8-bit product
P <= p7 & p6 & p5 & p4 & p3 & p2 & p1 & p0;

-- Convert 8-bit binary product into decimal digits

binary_to_integer: process(P)
-- This process triggers whenever the signal 'P' changes.
-- Inside, the 8-bit binary vector 'P' is converted to an integer ('num').
-- The integer is then split into two decimal digits: tens (digit_1) and ones (digit_2).
-- These digits are later converted to BCD and displayed on 7-segment displays.

 variable num : integer;
  begin
   num := to_integer(unsigned(P));  -- Convert the 8-bit binary number to integer

   -- Code to extract the digits
   digit_1 <= num / 10; -- Extract tens digit using integer divide by 10
   digit_2 <= num mod 10; -- Extract ones digit integer mod 10
  end process binary_to_integer;

 -- Convert decimal digits to 4-bit BCD for display
integer_to_bcd: process(digit_1,digit_2)
-- This process triggers whenever the signal digit_1 and digit_2 changes.
-- Inside, each of the two digits is converted to a 4-bit bcd number (bcd1 and bcd2).
  begin
   bcd1 <= std_logic_vector(to_unsigned(digit_1, 4)); -- Tens digit to BCD.
   bcd2 <= std_logic_vector(to_unsigned(digit_2, 4)); -- Ones digit to BCD.
  end process integer_to_bcd;

 -- Mapping BCD digits to 7-segment display using
 -- portmapping with the bcd_to_decimal entity
display_tens: BCD_to_decimal port map(bcd1, seg_display_1); --First 7 segment display displays the tens digit.
display_ones: BCD_to_decimal port map(bcd2, seg_display_2); --Second 7 segment display displays the zeroes digit.

end multiplier_arch;
