-- Including the IEEE standard logic package for using std_logic types and operations.
library ieee;
use ieee.std_logic_1164.all;

-- Entity declaration for the BCD to 7-segment decoder.
-- This module converts a 4-bit Binary-Coded Decimal (BCD) input into the corresponding
-- 7-segment display code used to visually represent decimal digits (0?9).
entity BCD_to_decimal is
 port (
        bcd : in std_logic_vector(3 downto 0);  --BCD input
        segment7 : out std_logic_vector(6 downto 0)  -- 7 bit decoded output.
    );
 end BCD_to_decimal;--'a' corresponds to MSB of segment7 and g corresponds to LSB of segment7.

 architecture Behavioral of BCD_to_decimal is
 begin
 with  bcd select
-- The 'with-select' statement maps each BCD input value to a specific 7-segment pattern.
-- Each bit in 'segment7' corresponds to one segment of a standard 7-segment display (a?g).
 -- A logic '0' turns ON a segment, while '1' turns it OFF (common anode display assumption).

 segment7 <= "1000000" when "0000",  -- '0'
            "1111001" when "0001",  -- '1'
            "0100100" when "0010",  -- '2'
            "0110000" when "0011",  -- '3'
            "0011001" when "0100",  -- '4'
            "0010010" when "0101",  -- '5'
            "0000010" when "0110",  -- '6'
            "1111000" when "0111",  -- '7'
            "0000000" when "1000",  -- '8'
            "0011000" when "1001",  -- '9'
	    -- For any BCD input outside 0?9, all segments are turned OFF to prevent misrepresentation.
            "1111111" when others;
 end Behavioral;



