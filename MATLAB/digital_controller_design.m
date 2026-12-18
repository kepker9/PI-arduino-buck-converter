clc; clear; close all;

s = tf('s');

Vin = 9;
L = 1e-3;
C = 100e-6;
R = 51;

G = Vin/(L*C*s^2 + L/R*s + 1);
H = 1500/(s+1500);

Kp = 0.0025;
Ki = 10;

Dc = Kp + Ki/s;

T = feedback(Dc*G,H);

% Sampling frequency
BW = bandwidth(T)

fs_min = 10*BW/(2*pi)

fs = 2000
Ts = 1/fs

% Tustin discretization

Dc_digital = c2d(Dc,Ts,'tustin')
[b,a] = tfdata(Dc_digital,'v')

% Sampled plant and sensing path

Gd = c2d(G,Ts,'zoh');
Pd = c2d(G*H,Ts,'zoh');

Loop_d = Dc_digital*Pd;

Td = minreal(Gd*feedback(Dc_digital,Pd));

% digital system verification

isstable(Td)
stepinfo(Td)

[GM,PM] = margin(Loop_d);

GM_dB = 20*log10(GM)
PM

% Step response comparison

figure;
step(T,Td,0.15);
grid on;

legend('Continuous controller', ...
       'Digital controller');

title('Continuous vs. Digital Control');