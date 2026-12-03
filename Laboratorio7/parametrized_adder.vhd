library ieee;
use ieee.std_logic_1164.all;

entity n_bit_adder is
    generic (
        N : positive := 4 -- Tamaño por defecto (se puede cambiar al instanciar)
    );
    port (
        A, B : in  std_logic_vector(N-1 downto 0);
        Cin  : in  std_logic := '0';
        S    : out std_logic_vector(N-1 downto 0);
        Cout : out std_logic
    );
end entity;

architecture structural of n_bit_adder is
    -- Vector de N+1 bits para manejar toda la cadena de acarreos
    signal c : std_logic_vector(N downto 0);
begin

    -- Conectamos el acarreo inicial al primer cable de la cadena
    c(0) <= Cin;

    -- Replicamos N instancias del full_adder
    gen_adders : for i in 0 to N-1 generate
        FA_i : entity work.full_adder
            port map (
                A    => A(i),
                B    => B(i),
                Cin  => c(i),    -- Recibe el acarreo de la etapa anterior
                S    => S(i),
                Cout => c(i+1)   -- Entrega su acarreo a la siguiente etapa
            );
    end generate;

    -- El último acarreo generado es el Cout final
    Cout <= c(N);

end structural;