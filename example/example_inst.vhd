	component example is
		port (
			clk_clk             : in  std_logic                    := 'X';             -- clk
			i2c_external_sda_in : in  std_logic                    := 'X';             -- sda_in
			i2c_external_scl_in : in  std_logic                    := 'X';             -- scl_in
			i2c_external_sda_oe : out std_logic;                                       -- sda_oe
			i2c_external_scl_oe : out std_logic;                                       -- scl_oe
			irq_export          : in  std_logic_vector(7 downto 0) := (others => 'X'); -- export
			reset_n_reset_n     : in  std_logic                    := 'X'              -- reset_n
		);
	end component example;

	u0 : component example
		port map (
			clk_clk             => CONNECTED_TO_clk_clk,             --          clk.clk
			i2c_external_sda_in => CONNECTED_TO_i2c_external_sda_in, -- i2c_external.sda_in
			i2c_external_scl_in => CONNECTED_TO_i2c_external_scl_in, --             .scl_in
			i2c_external_sda_oe => CONNECTED_TO_i2c_external_sda_oe, --             .sda_oe
			i2c_external_scl_oe => CONNECTED_TO_i2c_external_scl_oe, --             .scl_oe
			irq_export          => CONNECTED_TO_irq_export,          --          irq.export
			reset_n_reset_n     => CONNECTED_TO_reset_n_reset_n      --      reset_n.reset_n
		);

