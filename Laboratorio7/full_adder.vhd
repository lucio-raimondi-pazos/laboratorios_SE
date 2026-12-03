library ieee;
use ieee.std_logic_1164.all;

entity full_adder is
    port (
        A, B, Cin : in  std_logic;
        S, Cout   : out std_logic
    );
end entity;

architecture arch of full_adder is
    -- Señales internas para conectar los dos Half Adders
    signal s1, c1, c2 : std_logic;
begin

    -- Primer Half Adder: suma A y B
    HA1 : entity work.HalfAdder
        port map (
            A    => A,
            B    => B,
            S    => s1,
            Cout => c1
        );

    -- Segundo Half Adder: suma el resultado anterior (s1) con Cin
    HA2 : entity work.HalfAdder
        port map (
            A    => s1,
            B    => Cin,
            S    => S,
            Cout => c2
        );

    -- El acarreo de salida final es el OR de ambos acarreos
    Cout <= c1 or c2;

end arch;