library ieee;
use ieee.std_logic_1164.all;

entity HalfAdder is port(
	A,B: in std_logic;
	S,Cout: out std_logic
);
end entity;

architecture arch of HalfAdder is
begin
	S <= A xor B;
	Cout <= A and B;
end arch;