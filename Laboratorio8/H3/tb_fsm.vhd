library ieee;
use ieee.std_logic_1164.all;

entity tb_fsm is
end entity tb_fsm;

architecture sim of tb_fsm is

    constant CLK_PERIOD : time := 20 ns;

    signal reset    : std_logic := '0';
    signal clock    : std_logic := '0';
    signal val      : std_logic := '0';
    signal cod_ok   : std_logic := '0';
    signal LED0     : std_logic;
    signal LED1     : std_logic;
    signal LED2     : std_logic;
    signal sim_done : boolean   := false;

begin

    -- Instanciación de la FSM
    dut : entity work.fsm
        port map (
            reset  => reset,
            clock  => clock,
            val    => val,
            cod_ok => cod_ok,
            LED0   => LED0,
            LED1   => LED1,
            LED2   => LED2
        );

    -- Generador de reloj (se detiene automáticamente al finalizar)
    clk_process : process
    begin
        while not sim_done loop
            clock <= '0';
            wait for CLK_PERIOD / 2;
            clock <= '1';
            wait for CLK_PERIOD / 2;
        end loop;
        wait;
    end process;

    -- Proceso de estímulos y verificación con assert
    stim_process : process
    begin
        -- 1. Reset inicial -> debe quedar en ESPERA (LED0 = '1')
        reset  <= '1';
        val    <= '0';
        cod_ok <= '0';
        wait until rising_edge(clock);
        wait for 2 ns;
        reset  <= '0';
        wait until rising_edge(clock);
        wait for 2 ns;
        assert (LED0 = '1' and LED1 = '0' and LED2 = '0')
            report "ERROR [Test 1 - Reset]: Se esperaba ESPERA (LED0=1, LED1=0, LED2=0)"
            severity error;

        -- 2. Cambiar cod_ok SIN pulsar val -> debe permanecer en ESPERA
        cod_ok <= '1';
        wait until rising_edge(clock);
        wait for 2 ns;
        assert (LED0 = '1' and LED1 = '0' and LED2 = '0')
            report "ERROR [Test 2 - Permanencia]: Cambio cod_ok sin val y se altero ESPERA"
            severity error;

        -- 3. Validación exitosa (val=1, cod_ok=1) -> pasa a ACEPTADO (LED1 = '1')
        val <= '1';
        wait until rising_edge(clock);
        wait for 2 ns;
        val <= '0';
        assert (LED0 = '0' and LED1 = '1' and LED2 = '0')
            report "ERROR [Test 3 - Aceptado]: Se esperaba ACEPTADO (LED0=0, LED1=1, LED2=0)"
            severity error;

        -- 4. Cambiar cod_ok SIN pulsar val -> debe permanecer en ACEPTADO
        cod_ok <= '0';
        wait until rising_edge(clock);
        wait for 2 ns;
        assert (LED0 = '0' and LED1 = '1' and LED2 = '0')
            report "ERROR [Test 4 - Permanencia]: Cambio cod_ok sin val y se altero ACEPTADO"
            severity error;

        -- 5. Validación fallida (val=1, cod_ok=0) -> pasa a RECHAZADO (LED2 = '1')
        val <= '1';
        wait until rising_edge(clock);
        wait for 2 ns;
        val <= '0';
        assert (LED0 = '0' and LED1 = '0' and LED2 = '1')
            report "ERROR [Test 5 - Rechazado]: Se esperaba RECHAZADO (LED0=0, LED1=0, LED2=1)"
            severity error;

        -- 6. Validación exitosa desde RECHAZADO -> pasa a ACEPTADO (LED1 = '1')
        cod_ok <= '1';
        val    <= '1';
        wait until rising_edge(clock);
        wait for 2 ns;
        val    <= '0';
        assert (LED0 = '0' and LED1 = '1' and LED2 = '0')
            report "ERROR [Test 6 - Rechazado a Aceptado]: Se esperaba ACEPTADO (LED0=0, LED1=1, LED2=0)"
            severity error;

        -- 7. Prioridad del reset sobre validación (reset=1 y val=1) -> vuelve a ESPERA
        reset  <= '1';
        val    <= '1';
        cod_ok <= '0';
        wait until rising_edge(clock);
        wait for 2 ns;
        reset  <= '0';
        val    <= '0';
        wait until rising_edge(clock);
        wait for 2 ns;
        assert (LED0 = '1' and LED1 = '0' and LED2 = '0')
            report "ERROR [Test 7 - Prioridad Reset]: El reset no prevalecio sobre val"
            severity error;

        report "Simulacion finalizada: todos los assert pasaron correctamente." severity note;
        sim_done <= true;
        wait;
    end process;

end architecture sim;