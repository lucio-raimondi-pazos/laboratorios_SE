library IEEE;
use IEEE.STD_LOGIC_1164.ALL;

entity tb_half_adder is
end tb_half_adder;

architecture behavior of tb_half_adder is 

    component HalfAdder is
        port(
            A, B    : in  std_logic;
            S, Cout : out std_logic
        );
    end component;
    
    -- Inputs initialized to 0
    signal a : std_logic := '0';
    signal b : std_logic := '0';

    -- Outputs
    signal sum   : std_logic;
    signal carry : std_logic;

begin

    uut: HalfAdder
    port map (
        A    => a,
        B    => b,
        S    => sum,
        Cout => carry
    );

    -- Stimulus process
    stim_proc: process
    begin		
        -- Caso 1: 0 + 0 -> S = 0, Cout = 0
        a <= '0'; b <= '0';
        wait for 10 ns;
        assert sum = '0'
            report "Fallo en S | Entradas: A=" & std_logic'image(a) & " B=" & std_logic'image(b) &
                   " | Obtenido=" & std_logic'image(sum) & " Esperado='0'"
            severity error;
        assert carry = '0'
            report "Fallo en Cout | Entradas: A=" & std_logic'image(a) & " B=" & std_logic'image(b) &
                   " | Obtenido=" & std_logic'image(carry) & " Esperado='0'"
            severity error;

        -- Caso 2: 0 + 1 -> S = 1, Cout = 0
        a <= '1'; b <= '1';
        wait for 10 ns;
        assert sum = '0'
            report "Fallo en S | Entradas: A=" & std_logic'image(a) & " B=" & std_logic'image(b) &
                   " | Obtenido=" & std_logic'image(sum) & " Esperado='1'"
            severity error;
        assert carry = '0'
            report "Fallo en Cout | Entradas: A=" & std_logic'image(a) & " B=" & std_logic'image(b) &
                   " | Obtenido=" & std_logic'image(carry) & " Esperado='0'"
            severity error;

        -- Caso 3: 1 + 0 -> S = 1, Cout = 0
        a <= '1'; b <= '0';
        wait for 10 ns;
        assert sum = '1'
            report "Fallo en S | Entradas: A=" & std_logic'image(a) & " B=" & std_logic'image(b) &
                   " | Obtenido=" & std_logic'image(sum) & " Esperado='1'"
            severity error;
        assert carry = '0'
            report "Fallo en Cout | Entradas: A=" & std_logic'image(a) & " B=" & std_logic'image(b) &
                   " | Obtenido=" & std_logic'image(carry) & " Esperado='0'"
            severity error;

        -- Caso 4: 1 + 1 -> S = 0, Cout = 1
        a <= '1'; b <= '1';
        wait for 10 ns;
        assert sum = '0'
            report "Fallo en S | Entradas: A=" & std_logic'image(a) & " B=" & std_logic'image(b) &
                   " | Obtenido=" & std_logic'image(sum) & " Esperado='0'"
            severity error;
        assert carry = '1'
            report "Fallo en Cout | Entradas: A=" & std_logic'image(a) & " B=" & std_logic'image(b) &
                   " | Obtenido=" & std_logic'image(carry) & " Esperado='1'"
            severity error;

        -- Mensaje informativo al finalizar sin errores
        report "Simulacion finalizada: todas las comprobaciones completadas." severity note;

        -- Stop simulation
        wait; 
    end process;

end behavior;
