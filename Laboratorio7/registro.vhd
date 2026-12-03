library ieee;
	use ieee.std_logic_1164.all;

entity registro is
	-- Por default se define con 4 registros, sino se define al usar
	generic(
		n : integer := 4
	);
	port(
		-- Primer entrada al flipflop 
		-- Clock que determina cuando hay corrimiento de registro
		D_ext, clk : in std_logic;
		
		-- Salidas en paralelo de los n registros
		Q_ext      : out std_logic_vector(0 to n-1)
	);
end entity registro;

architecture uno of registro is
	signal Q : std_logic_vector(0 to n-1);
begin
	process(clk)
	begin
		if rising_edge(clk) then
			Q(0) <= D_ext;
			for i in 1 to n-1 loop
				Q(i) <= Q(i-1);
			end loop;
		end if;
	end process;

	Q_ext <= Q;
end architecture uno;