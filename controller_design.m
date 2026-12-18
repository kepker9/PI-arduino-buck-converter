clc; clear; close all;

s = tf('s');

Vin = 9;
L = 1e-3;
C = 100e-6;
R = 51;


G = Vin/(L*C*s^2 + L/R*s + 1);
H = 1500/(s+1500);

% Initial PI controller

Kp = 0.001;
Ki = 4;

Dc = Kp + Ki/s;


sisotool(G*H,Dc);