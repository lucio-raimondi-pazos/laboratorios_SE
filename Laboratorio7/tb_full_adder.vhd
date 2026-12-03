library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all; -- Necesaria para to_unsigned

entity tb_full_adder is
end entity;

architecture sim of tb_full_adder is
    signal A, B, Cin : std_logic := '0';
    signal S, Cout   : std_logic;
begin

    -- Instanciación del full_adder
    DUT : entity work.full_adder
        port map (
            A    => A,
            B    => B,
            Cin  => Cin,
            S    => S,
            Cout => Cout
        );

    -- Proceso de estímulos y verificación
    stim_proc : process
        variable entradas : std_logic_vector(2 downto 0);
        variable exp_s    : std_logic;
        variable exp_cout : std_logic;
    begin
        for i in 0 to 7 loop
            entradas := std_logic_vector(to_unsigned(i, 3));
            A <= entradas(2); B <= entradas(1); Cin <= entradas(0);
            wait for 10 ns;

            -- Calculamos los valores esperados para esta iteración
            exp_s    := entradas(2) xor entradas(1) xor entradas(0);
            exp_cout := (entradas(2) and entradas(1)) or
                        (entradas(0) and (entradas(2) xor entradas(1)));

            -- Comprobar S y Cout mediante assert
            assert (S = exp_s and Cout = exp_cout)
                report "Fallo en iteracion i=" & integer'image(i) &
                       " | Esperado S=" & std_logic'image(exp_s) &
                       " Cout=" & std_logic'image(exp_cout) &
                       " | Obtenido S=" & std_logic'image(S) &
                       " Cout=" & std_logic'image(Cout)
                severity error;
        end loop;

        assert false
            report "Simulación finalizada."
            severity note;
        wait;
    end process;

end sim;