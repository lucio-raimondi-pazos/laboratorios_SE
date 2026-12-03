library ieee;
use ieee.std_logic_1164.all;

entity control_acceso_top is
    port (
        CLOCK_50 : in  std_logic;
        KEY0     : in  std_logic; -- Reset físico (activo en bajo)
        KEY1     : in  std_logic; -- Validar físico (activo en bajo)
        SW       : in  std_logic_vector(3 downto 0);
        LED0     : out std_logic; -- Espera
        LED1     : out std_logic; -- Aceptado
        LED2     : out std_logic  -- Rechazado
    );
end entity control_acceso_top;

architecture structural of control_acceso_top is
    signal s_key0_n : std_logic; -- KEY0 invertido (activo en alto)
    signal s_reset  : std_logic; -- Reset sincronizado hacia la FSM
    signal s_val    : std_logic; -- Pulso de validación hacia la FSM
    signal s_cod_ok : std_logic; -- Resultado de la comparación con 1010
begin

    -- Inversión de KEY0
    s_key0_n <= not KEY0;

    -- Comparador combinacional del código
    s_cod_ok <= '1' when SW = "1010" else '0';

    u_sync_rst : entity work.sincronizador_2ff
        port map (
            clk           => CLOCK_50,
            entrada_async => s_key0_n,
            salida_sync   => s_reset
        );

    -- Sincronizador + detector de flanco para KEY1
    u_dval : entity work.detector
        port map (
            clk    => CLOCK_50,
            key    => KEY1,
            salida => s_val
        );

    -- Máquina de estados (FSM)
    u_fsm : entity work.fsm
        port map (
            reset  => s_reset,
            clock  => CLOCK_50,
            val    => s_val,
            cod_ok => s_cod_ok,
            LED0   => LED0,
            LED1   => LED1,
            LED2   => LED2
        );

end architecture structural;