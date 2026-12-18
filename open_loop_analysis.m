clc; clear; close all;

s = tf('s');

Vin = 9;
L = 1e-3;
C = 100e-6;
R = 51;

G = Vin/(L*C*s^2 + L/R*s + 1);

pole(G)
isstable(G)

wn = 1/sqrt(L*C)
zeta = sqrt(L/C)/(2*R)

figure;
step(0.01*G);
grid on;
title('Open-Loop Step Response');

figure;
bode(G);
grid on;
title('Open-Loop Bode Diagram');


sisotool(G);