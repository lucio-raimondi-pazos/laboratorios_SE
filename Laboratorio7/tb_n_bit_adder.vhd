library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;


entity tb_n_bit_adder is
end entity;

architecture sim of tb_n_bit_adder is
	constant N : positive := 4;
	
	signal A,B: std_logic_vector(N-1 downto 0);
	signal Cin: std_logic := '0';
	signal S: std_logic_vector(N-1 downto 0);
	signal Cout: std_logic;
	
	begin
    -- UUT : entity work.n_bit_adder
    --     generic map (
    --         N => N
    --     )
    --     port map (
    --         A    => A,
    --         B    => B,
    --         Cin  => Cin,
    --         S    => S,
    --         Cout => Cout
    --     );

    UUT : entity work.four_bit_adder
        port map (
            a1    => A(0),
            a2    => A(1),
            a3    => A(2),
            a4    => A(3),
            b1    => B(0),
            b2    => B(1),
            b3    => B(2),
            b4    => B(3),
				Cin 	=> Cin,
            s1    => S(0),
            s2    => S(1),
            s3    => S(2),
            s4    => S(3),
            Cout => Cout
        );
test_process: process
	 variable esperado: unsigned(N downto 0);
    begin
        for a_int in 0 to 2**N - 1 loop
            for b_int in 0 to 2**N - 1 loop
                for cin_int in 0 to 1 loop
                    A <= std_logic_vector(to_unsigned(a_int, N));
                    B <= std_logic_vector(to_unsigned(b_int, N));

                    if cin_int = 0 then
                        Cin <= '0';
                    else
                        Cin <= '1';
                    end if;

                    wait for 10 ns;

                    esperado := to_unsigned(a_int + b_int + cin_int, N + 1);
                    assert (Cout & S) = std_logic_vector(esperado)
                        report "Fallo en A=" & integer'image(a_int) &
                               " B=" & integer'image(b_int) &
                               " Cin=" & integer'image(cin_int)
                        severity error;
                end loop;
            end loop;
        end loop;

        assert false
            report "Simulación finalizada."
            severity note;
        wait;
    end process;
	end sim;
	
		
