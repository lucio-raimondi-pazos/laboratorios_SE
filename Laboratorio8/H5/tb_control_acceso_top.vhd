library ieee;
use ieee.std_logic_1164.all;

entity tb_control_acceso_top is
end entity tb_control_acceso_top;

architecture sim of tb_control_acceso_top is

    constant CLK_PERIOD : time := 20 ns; -- 50 MHz

    -- Señales físicas (KEY0 y KEY1 en reposo = '1' porque son activos en bajo)
    signal CLOCK_50 : std_logic := '0';
    signal KEY0     : std_logic := '1';
    signal KEY1     : std_logic := '1';
    signal SW       : std_logic_vector(3 downto 0) := "0000";
    signal LED0     : std_logic;
    signal LED1     : std_logic;
    signal LED2     : std_logic;
    signal sim_done : boolean := false;

begin

    -- Instanciación del Top-Level
    dut : entity work.control_acceso_top
        port map (
            CLOCK_50 => CLOCK_50,
            KEY0     => KEY0,
            KEY1     => KEY1,
            SW       => SW,
            LED0     => LED0,
            LED1     => LED1,
            LED2     => LED2
        );

    -- Generador de reloj de 50 MHz
    clk_process : process
    begin
        while not sim_done loop
            CLOCK_50 <= '0';
            wait for CLK_PERIOD / 2;
            CLOCK_50 <= '1';
            wait for CLK_PERIOD / 2;
        end loop;
        wait;
    end process;

    -- Estímulos y verificación con assert
    stim_process : process
    begin
        -- 1. Reset inicial presionando KEY0 (activo en bajo)
        KEY0 <= '0';
        KEY1 <= '1';
        SW   <= "0000";
        wait for CLK_PERIOD * 5;
        KEY0 <= '1'; -- Soltar reset
        wait for CLK_PERIOD * 5;
        assert (LED0 = '1' and LED1 = '0' and LED2 = '0')
            report "ERROR [Test 1 - Reset]: Se esperaba ESPERA (LED0=1)"
            severity error;

        -- 2. Cambiar SW a 1010 SIN pulsar KEY1 -> debe permanecer en ESPERA
        SW <= "1010";
        wait for CLK_PERIOD * 5;
        assert (LED0 = '1' and LED1 = '0' and LED2 = '0')
            report "ERROR [Test 2 - Permanencia]: Cambio SW sin validar y se altero ESPERA"
            severity error;

        -- 3. Validar código correcto (1010) pulsando KEY1 -> pasa a ACEPTADO (LED1=1)
        KEY1 <= '0';
        wait for CLK_PERIOD * 3;
        KEY1 <= '1';
        wait for CLK_PERIOD * 5;
        assert (LED0 = '0' and LED1 = '1' and LED2 = '0')
            report "ERROR [Test 3 - Aceptado]: Se esperaba ACEPTADO (LED1=1)"
            severity error;

        -- 4. Cambiar SW a 0101 SIN pulsar KEY1 -> debe permanecer en ACEPTADO
        SW <= "0101";
        wait for CLK_PERIOD * 5;
        assert (LED0 = '0' and LED1 = '1' and LED2 = '0')
            report "ERROR [Test 4 - Permanencia]: Cambio SW sin validar y se altero ACEPTADO"
            severity error;

        -- 5. Validar código incorrecto (0101) pulsando KEY1 -> pasa a RECHAZADO (LED2=1)
        KEY1 <= '0';
        wait for CLK_PERIOD * 3;
        KEY1 <= '1';
        wait for CLK_PERIOD * 5;
        assert (LED0 = '0' and LED1 = '0' and LED2 = '1')
            report "ERROR [Test 5 - Rechazado]: Se esperaba RECHAZADO (LED2=1)"
            severity error;

        -- 6. Validar código correcto (1010) desde RECHAZADO -> vuelve a ACEPTADO (LED1=1)
        SW <= "1010";
        wait for CLK_PERIOD * 2;
        KEY1 <= '0';
        wait for CLK_PERIOD * 3;
        KEY1 <= '1';
        wait for CLK_PERIOD * 5;
        assert (LED0 = '0' and LED1 = '1' and LED2 = '0')
            report "ERROR [Test 6 - Rechazado a Aceptado]: Se esperaba ACEPTADO (LED1=1)"
            severity error;

        -- 7. Prioridad de KEY0 (reset) sobre KEY1 (validar) -> vuelve a ESPERA (LED0=1)
        SW   <= "0011";
        KEY0 <= '0';
        KEY1 <= '0';
        wait for CLK_PERIOD * 5;
        KEY0 <= '1';
        KEY1 <= '1';
        wait for CLK_PERIOD * 5;
        assert (LED0 = '1' and LED1 = '0' and LED2 = '0')
            report "ERROR [Test 7 - Prioridad Reset]: KEY0 no prevalecio sobre KEY1"
            severity error;

        report "Simulacion del top-level finalizada: todos los assert pasaron." severity note;
        sim_done <= true;
        wait;
    end process;

end architecture sim;