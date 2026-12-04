-- Including the IEEE standard logic package for using std_logic types and operations.
library ieee;
library ieee;
use ieee.std_logic_1164.all;

-- Define the testbench entity
-- A testbench has no ports because it is not connected to any external hardware
entity multiplier_test_tb is
end multiplier_test_tb;

architecture stimulus of multiplier_test_tb is
    component multiplication_test is
        port (a0, a1, a2, a3: in std_logic;
              Pout : out std_logic_vector(7 downto 0);
              digit1, digit2: out integer;
              seg_display_1, seg_display_2 : out std_logic_vector(6 downto 0)
        );
    end component;

-- Declare internal signals to connect to the component ports
    signal a0, a1, a2, a3: std_logic;
    signal Pout: std_logic_vector(7 downto 0);
    signal digit1, digit2: integer;
    signal seg_display_1, seg_display_2 : std_logic_vector(6 downto 0);

begin
-- Instantiate the Unit Under Test (UUT)
-- Connecting each signal in the testbench to the corresponding port of the UUT
    UUT : multiplication_test port map(
        a0 => a0,
        a1 => a1,
        a2 => a2,
        a3 => a3,
        Pout => Pout,
        digit1 => digit1,
        digit2 => digit2,
        seg_display_1 => seg_display_1,
        seg_display_2 => seg_display_2
    );
  process
   begin
-- Test Case 0: 0 * 6 = 0
a0 <= '0'; a1 <= '0'; a2 <= '0'; a3 <= '0';
wait for 100 ps;
assert Pout = "00000000" report "Case 0 failed: 0*6 should be 0" severity error;
assert seg_display_1 = "1000000" report "Case 0 failed: tens digit should be 0 (seg_display_1)" severity error;
assert seg_display_2 = "1000000" report "Case 0 failed: ones digit should be 0 (seg_display_2)" severity error;

-- Test Case 1: 1 * 6 = 6
a0 <= '1'; a1 <= '0'; a2 <= '0'; a3 <= '0';
wait for 100 ps;
assert Pout = "00000110" report "Case 1 failed: 1*6 should be 6" severity error;
assert seg_display_1 = "1000000" report "Case 1 failed: tens digit should be 0 (seg_display_1)" severity error;
assert seg_display_2 = "0000010" report "Case 1 failed: ones digit should be 6 (seg_display_2)" severity error;

-- Test Case 2: 2 * 6 = 12
a0 <= '0'; a1 <= '1'; a2 <= '0'; a3 <= '0';
wait for 100 ps;
assert Pout = "00001100" report "Case 2 failed: 2*6 should be 12" severity error;
assert seg_display_1 = "1111001" report "Case 2 failed: tens digit should be 1 (seg_display_1)" severity error;
assert seg_display_2 = "0100100" report "Case 2 failed: ones digit should be 2 (seg_display_2)" severity error;

-- Test Case 3: 3 * 6 = 18
a0 <= '1'; a1 <= '1'; a2 <= '0'; a3 <= '0';
wait for 100 ps;
assert Pout = "00010010" report "Case 3 failed: 3*6 should be 18" severity error;
assert seg_display_1 = "1111001" report "Case 3 failed: tens digit should be 1 (seg_display_1)" severity error;
assert seg_display_2 = "0000000" report "Case 3 failed: ones digit should be 8 (seg_display_2)" severity error;

-- Test Case 4: 4 * 6 = 24
a0 <= '0'; a1 <= '0'; a2 <= '1'; a3 <= '0';
wait for 100 ps;
assert Pout = "00011000" report "Case 4 failed: 4*6 should be 24" severity error;
assert seg_display_1 = "0100100" report "Case 4 failed: tens digit should be 2 (seg_display_1)" severity error;
assert seg_display_2 = "0011001" report "Case 4 failed: ones digit should be 4 (seg_display_2)" severity error;

-- Test Case 5: 5 * 6 = 30
a0 <= '1'; a1 <= '0'; a2 <= '1'; a3 <= '0';
wait for 100 ps;
assert Pout = "00011110" report "Case 5 failed: 5*6 should be 30" severity error;
assert seg_display_1 = "0110000" report "Case 5 failed: tens digit should be 3 (seg_display_1)" severity error;
assert seg_display_2 = "1000000" report "Case 5 failed: ones digit should be 0 (seg_display_2)" severity error;

-- Test Case 6: 6 * 6 = 36
a0 <= '0'; a1 <= '1'; a2 <= '1'; a3 <= '0';
wait for 100 ps;
assert Pout = "00100100" report "Case 6 failed: 6*6 should be 36" severity error;
assert seg_display_1 = "0110000" report "Case 6 failed: tens digit should be 3 (seg_display_1)" severity error;
assert seg_display_2 = "0000010" report "Case 6 failed: ones digit should be 6 (seg_display_2)" severity error;

-- Test Case 7: 7 * 6 = 42
a0 <= '1'; a1 <= '1'; a2 <= '1'; a3 <= '0';
wait for 100 ps;
assert Pout = "00101010" report "Case 7 failed: 7*6 should be 42" severity error;
assert seg_display_1 = "0011001" report "Case 7 failed: tens digit should be 4 (seg_display_1)" severity error;
assert seg_display_2 = "0100100" report "Case 7 failed: ones digit should be 2 (seg_display_2)" severity error;

-- Test Case 8: 8 * 6 = 48
a0 <= '0'; a1 <= '0'; a2 <= '0'; a3 <= '1';
wait for 100 ps;
assert Pout = "00110000" report "Case 8 failed: 8*6 should be 48" severity error;
assert seg_display_1 = "0011001" report "Case 8 failed: tens digit should be 4 (seg_display_1)" severity error;
assert seg_display_2 = "0000000" report "Case 8 failed: ones digit should be 8 (seg_display_2)" severity error;

-- Test Case 9: 9 * 6 = 54
a0 <= '1'; a1 <= '0'; a2 <= '0'; a3 <= '1';
wait for 100 ps;
assert Pout = "00110110" report "Case 9 failed: 9*6 should be 54" severity error;
assert seg_display_1 = "0010010" report "Case 9 failed: tens digit should be 5 (seg_display_1)" severity error;
assert seg_display_2 = "0011001" report "Case 9 failed: ones digit should be 4 (seg_display_2)" severity error;

-- Test Case 10: 10 * 6 = 60
a0 <= '0'; a1 <= '1'; a2 <= '0'; a3 <= '1';
wait for 100 ps;
assert Pout = "00111100" report "Case 10 failed: 10*6 should be 60" severity error;
assert seg_display_1 = "0000010" report "Case 10 failed: tens digit should be 6 (seg_display_1)" severity error;
assert seg_display_2 = "1000000" report "Case 10 failed: ones digit should be 0 (seg_display_2)" severity error;

-- Test Case 11: 11 * 6 = 66
a0 <= '1'; a1 <= '1'; a2 <= '0'; a3 <= '1';
wait for 100 ps;
assert Pout = "01000010" report "Case 11 failed: 11*6 should be 66" severity error;
assert seg_display_1 = "0000010" report "Case 11 failed: tens digit should be 6 (seg_display_1)" severity error;
assert seg_display_2 = "0000010" report "Case 11 failed: ones digit should be 6 (seg_display_2)" severity error;

-- Test Case 12: 12 * 6 = 72
a0 <= '0'; a1 <= '0'; a2 <= '1'; a3 <= '1';
wait for 100 ps;
assert Pout = "01001000" report "Case 12 failed: 12*6 should be 72" severity error;
assert seg_display_1 = "0000000" report "Case 12 failed: tens digit should be 7 (seg_display_1)" severity error;
assert seg_display_2 = "0100100" report "Case 12 failed: ones digit should be 2 (seg_display_2)" severity error;

-- Test Case 13: 13 * 6 = 78
a0 <= '1'; a1 <= '0'; a2 <= '1'; a3 <= '1';
wait for 100 ps;
assert Pout = "01001110" report "Case 13 failed: 13*6 should be 78" severity error;
assert seg_display_1 = "0000000" report "Case 13 failed: tens digit should be 7 (seg_display_1)" severity error;
assert seg_display_2 = "0000000" report "Case 13 failed: ones digit should be 8 (seg_display_2)" severity error;

-- Test Case 14: 14 * 6 = 84
a0 <= '0'; a1 <= '1'; a2 <= '1'; a3 <= '1';
wait for 100 ps;
assert Pout = "01010100" report "Case 14 failed: 14*6 should be 84" severity error;
assert seg_display_1 = "0010000" report "Case 14 failed: tens digit should be 8 (seg_display_1)" severity error;
assert seg_display_2 = "0011001" report "Case 14 failed: ones digit should be 4 (seg_display_2)" severity error;

-- Test Case 15: 15 * 6 = 90
a0 <= '1'; a1 <= '1'; a2 <= '1'; a3 <= '1';
wait for 100 ps;
assert Pout = "01011010" report "Case 15 failed: 15*6 should be 90" severity error;
assert seg_display_1 = "0010000" report "Case 15 failed: tens digit should be 9 (seg_display_1)" severity error;
assert seg_display_2 = "1000000" report "Case 15 failed: ones digit should be 0 (seg_display_2)" severity error;
-- Final wait
wait; -- Stop process after completing the pattern
   end process ;

end architecture;
    

