-- Import standard libraries for logic and numeric operations
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

-- Entity definition for multiplication_test with input and output ports
entity multiplication_test is
port (a0, a1, a2, a3: in std_logic;               -- 4 input bits (a0 to a3)
      Pout : out std_logic_vector(7 downto 0);     -- 8-bit output of multiplication result
      digit1, digit2: out integer;                 -- Tens and ones digits for display
      seg_display_1, seg_display_2 : out std_logic_vector(6 downto 0)  -- 7-segment display outputs
    );
end multiplication_test;

-- Architecture defining the behavior of the multiplication circuit
architecture multiplication_arch of multiplication_test is

-- Component declaration for half adder
component half_adder is
port (A, B: in  STD_LOGIC;                -- Input bits A and B
        Sum_HA, Cout_HA  : out STD_LOGIC   -- Sum and carry output
   	 );
end component;

-- Component declaration for full adder
component full_adder is
port(C, D, Cin: in  STD_LOGIC;            -- Input bits C, D, and carry-in Cin
     Sum, Cout  : out STD_LOGIC            -- Sum and carry-out output
    );
end component;

-- Component declaration for BCD to 7-segment display conversion
component BCD_to_decimal is
 port (
        bcd : in std_logic_vector(3 downto 0);   -- BCD input (4 bits)
        segment7 : out std_logic_vector(6 downto 0)  -- 7-segment display output
    );
 end component;

-- Internal signal declarations for logic operations and outputs
signal Cin1, Cin2, Cin3, Cin4: std_logic;          -- Carry signals
signal p0, p1, p2, p3, p4, p5, p6, p7: std_logic;  -- Intermediate product signals
signal bcd1, bcd2 : std_logic_vector(3 downto 0);   -- BCD output for tens and ones digits
signal digit_1, digit_2: integer;                   -- Integer representation of digits
signal P: std_logic_vector(7 downto 0);             -- 8-bit product output

begin

-- Initialize p0 and p1 to facilitate multiplication logic
p0 <= '0';  -- Least significant bit of result
p1 <= a0;   -- Store input a0 for multiplication

-- Half adder for first bit of multiplication
HA_1: half_adder port map(a1, a0, p2, Cin1);

-- Full adder for second bit of multiplication
FA_1: full_adder port map(a2, a1, Cin1, p3, Cin2);

-- Full adder for third bit of multiplication
FA_2: full_adder port map(a3, a2, Cin2, p4, Cin3);

-- Half adder for last bit of multiplication
HA_2: half_adder port map(a3, Cin3, p5, Cin4);

-- Concatenate all intermediate signals to form the final product
p6 <= Cin4;  -- Carry from last half adder
p7 <= '0';   -- Set final carry to 0

-- Form final 8-bit product output
P <= p7 & p6 & p5 & p4 & p3 & p2 & p1 & p0;

-- Output the product to Pout
Pout <= P;

-- Process to convert the binary product to integer and extract digits
binary_to_integer: process(P)
    variable num : integer;
begin
        -- Convert the binary product to an integer
        num := to_integer(unsigned(P));

        -- Extract tens and ones place digits
        digit_1 <= num / 10;       -- Tens digit
        digit_2 <= num mod 10;     -- Ones digit

        -- In case of invalid input, set digits to 0
        digit_1 <= 0;
        digit_2 <= 0;
end process binary_to_integer;

-- Output the tens and ones digits
digit1 <= digit_1;
digit2 <= digit_2;

-- Convert extracted digits to BCD for display
integer_to_bcd: process(digit_1, digit_2)
  begin
   bcd1 <= std_logic_vector(to_unsigned(digit_1, 4));  -- Convert tens digit to BCD
   bcd2 <= std_logic_vector(to_unsigned(digit_2, 4));  -- Convert ones digit to BCD
  end process integer_to_bcd;

-- Display the tens and ones digits on the 7-segment displays
display_tens: BCD_to_decimal port map(bcd1, seg_display_1);
display_ones: BCD_to_decimal port map(bcd2, seg_display_2);

end multiplication_arch;