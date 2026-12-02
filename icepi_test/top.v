module top (
    input wire clk,
    output wire [4:0] led,

    input wire spi_miso,
    output wire spi_cs_n,
    output wire spi_sclk,
    output wire spi_mosi,
    output wire spi_mosi,

    output wire pwm_red,
    output wire pwm_green,
    output wire pwm_blue
);

    // Divide the board's 50 MHz clock down to 1 MHz.
    reg [4:0] divider = 5'd0;
    reg clock_1mhz_raw = 1'b0;

    always @(posedge clk) begin
        if (divider == 5'd24) begin
            divider <= 5'd0;
            clock_1mhz_raw <= ~clock_1mhz_raw;
        end else begin
            divider <= divider + 5'd1;
        end
    end

    wire clock_1mhz;

    DCCA clock_buffer (
        .CLKI(clock_1mhz_raw),
        .CE(1'b1),
        .CLKO(clock_1mhz)
    );

    // Reset the controller during startup.
    reg [3:0] startup_count = 4'd0;
    wire reset = (startup_count != 4'd15);

    always @(posedge clock_1mhz) begin
        if (reset)
            startup_count <= startup_count + 4'd1;
    end

    pot_rgb_controller controller_inst (
        .clk(clock_1mhz),
        .reset(reset),
        .miso(spi_miso),
        .red_pwm(led[0]),
        .green_pwm(led[1]),
        .blue_pwm(led[2]),
        .cs_n(spi_cs_n),
        .sclk(spi_sclk),
        .mosi(spi_mosi)
 );




    assign led[4:3] = 2'b00;
    //seprate the pwm signals for demonstration 
    assign pwm_red = led[0];
    assign pwm_green = led[1];
    assign pwm_blue = led[2];


endmodule