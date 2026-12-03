library ieee;
use ieee.std_logic_1164.all;

entity detector is
    port (
        clk  : in  std_logic;
        KEY1 : in  std_logic;
        LED0 : out std_logic
    );
end entity detector;

architecture arch of detector is
    component sincronizador_2ff is
        port (
            clk           : in  std_logic;
            entrada_async : in  std_logic;
            salida_sync   : out std_logic
        );
    end component;

    signal key1_sync  : std_logic;
    signal key1_prev  : std_logic := '0';
    signal estado_led : std_logic := '0';

begin

    u_sync : sincronizador_2ff
        port map (
            clk           => clk,
            entrada_async => KEY1,
            salida_sync   => key1_sync
        );
		 
    process(clk)
    begin
        if rising_edge(clk) then
            if (key1_prev = '1' and key1_sync = '0') then
                estado_led <= not estado_led;
            end if;
            key1_prev <= key1_sync;
        end if;
    end process;

    LED0 <= estado_led;

end architecture arch;