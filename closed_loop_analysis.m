clc; clear; close all;

s = tf('s');

Vin = 9;
L = 1e-3;
C = 100e-6;
R = 51;

G = Vin/(L*C*s^2 + L/R*s + 1);

%Feedback filter
H = 1500/(s+1500);

% PI controller
Kp = 0.0025;
Ki = 10;

Dc = Kp + Ki/s

Loop = Dc*G*H;
T = feedback(Dc*G,H);

% Performance analysis

Stable = isstable(T)
ClosedLoopPoles = pole(T)
Info = stepinfo(T)
Overshoot = Info.Overshoot
SettlingTime_ms = 1000*Info.SettlingTime
RiseTime_ms = 1000*Info.RiseTime
SS_Error_mV = 3000*abs(1-dcgain(T))

% Stability margins

[GM,PM,Wcg,Wcp] = margin(Loop);

GM_dB = 20*log10(GM)

PhaseMargin = PM

GainCrossover = Wcp

PhaseCrossover = Wcg

BW = bandwidth(T)

allmargin(Loop)



figure;
step(T,0.1);
grid on;

title('Closed-Loop Step Response');
xlabel('Time (s)');
ylabel('Normalized Output Response');


figure;
margin(Loop);
grid on;

title('Compensated Loop Bode Diagram');

