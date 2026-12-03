library ieee;
use ieee.std_logic_1164.all;

entity detector is
    port (
        clk  : in  std_logic;
        KEY : in  std_logic;
        salida : out std_logic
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

    signal key_sync  : std_logic;
    signal key_prev  : std_logic := '0';
    signal estado_led : std_logic := '0';

begin

    u_sync : sincronizador_2ff
        port map (
            clk           => clk,
            entrada_async => KEY,
            salida_sync   => key_sync
        );
		 
    process(clk)
    begin
        if rising_edge(clk) then
            if (key_prev = '1' and key_sync = '0') then
                salida <= '1';
            end if;
            key_prev <= key_sync;
        end if;
    end process;

end architecture arch;