library ieee;
use ieee.std_logic_1164.all;

entity cod_ok is port(
	SW: in std_logic_vector(3 downto 0);
	ok: out std_logic;
);
end cod_ok;


architecture arch of cod_ok is
begin
ok <= '1' when SW = "1010" else '0';
end arch