library ieee;
use ieee.std_logic_1164.all;

entity n_bit_adder is
    generic (
        N : positive := 4
    );
    port (
        A, B : in  std_logic_vector(N-1 downto 0);
        Cin  : in  std_logic := '0';
        S    : out std_logic_vector(N-1 downto 0);
        Cout : out std_logic
    );
end entity;

architecture structural of n_bit_adder is
    signal c : std_logic_vector(N downto 0);
begin
    c(0) <= Cin;

    gen_adders : for i in 0 to N-1 generate
        FA_i : entity work.full_adder
            port map (
                A    => A(i),
                B    => B(i),
                Cin  => c(i),   
                S    => S(i),
                Cout => c(i+1)   
            );
    end generate;

    Cout <= c(N);

end structural;