%% RPM Analysis

close all; clear; clc;

cd logs_rpm_debug;
% load  'rpm_debug_2026-01-18_14-42-48.mat';
% load  'rpm_debug_2026-01-18_14-59-01.mat';
% load  'rpm_debug_2026-01-18_18-39-49.mat';
% load  'rpm_debug_2026-01-18_18-41-42.mat';
% load  'rpm_debug_2026-01-18_18-43-20.mat';
% load  'rpm_debug_2026-01-18_18-44-17.mat';
load  'rpm_debug_2026-01-18_18-45-21.mat';
% load  'rpm_debug_2026-01-18_18-46-24.mat';
% load  'rpm_debug_2026-01-18_18-48-05.mat';

cd ..;

t_ticks = T.t_ticks;
level = T.level;

t_ticks_unwrapped = (unwrap_32bit_fast(t_ticks));
t_ticks_unwrapped = t_ticks_unwrapped - t_ticks_unwrapped(1);

tsec  = (t_ticks_unwrapped / f_timer_hz);
tmsec = (t_ticks_unwrapped / f_timer_hz) * 1e3;
tusec = (t_ticks_unwrapped / f_timer_hz) * 1e6;

numSamples = length(t_ticks);
toggle = zeros(numSamples,1);

for n = 2 : numSamples
    toggle(n) = xor(level(n-1), level(n));
end


RPM = [];
have_rising_edge = false;
have_falling_edge = false;
tsec_mid = 0;
t_mid_counter = 0;
compute_rpm = false;
idx_rpm = 1;
for n = 2 : numSamples
    % Detects rising edge
    if ((toggle(n) == 1) && (level(n) == 1))
        tsec_high = tsec(n);
        have_rising_edge = true;

    end

    % Detects falling edge
    if ((toggle(n) == 1) && (level(n) == 0))
        tsec_low = tsec(n);
        have_falling_edge = true;
    end

    % Computes the mid time instant during level high
    if (have_rising_edge && have_falling_edge)
        tsec_mid_prev = tsec_mid;
        if (tsec_low - tsec_high > 1e-5)
            tsec_mid = (tsec_low + tsec_high) / 2;
            have_rising_edge = false;
            have_falling_edge = false;
            compute_rpm = true;
            t_mid_counter = t_mid_counter + 1;
        end
    end

    if ((t_mid_counter > 1) && (compute_rpm))
        compute_rpm = false;
        RPM(idx_rpm,1) = 60 / (2 * (tsec_mid - tsec_mid_prev));
        tsec_rpm(idx_rpm) = tsec(n);
        idx_rpm = idx_rpm + 1;
    end

end


% for n = 1 : numSamples
%     switch level(n)
%         case 0
%             t_low = tsec;
%             t_mid = (t_high + t_low)/2;
%             if have_mid_prev
%                 delta_mid = t_mid - t_mid_prev;
%                 t_mid_prev = t_mid;
%             end
% 
%         case 1
%             t_high = tsec;
% 
% end


DEBUG = true;
if DEBUG
    figure,
    subplot(211), plot(t_ticks_unwrapped, '.'); 
    subplot(212), plot(tsec, '.');
    
    figure,
    subplot(211), stem(t_ticks_unwrapped, level); ylim([0, 1.1]);
    subplot(212), stem(tsec, level); ylim([0, 1.1]);

    figure,
    ax1 = subplot(211); stem(tsec, level); ylim([0, 1.1]), title('level');
    ax2 = subplot(212); stem(tsec, toggle); ylim([0, 1.1]); title('toggle');
    linkaxes([ax1 ax2], 'x');   % sincroniza zoom/pan no eixo X

    figure,
    ax1 = subplot(311); stem(tsec, level); ylim([0, 1.1]), title('level');
    ax2 = subplot(312); stem(tsec, toggle); ylim([0, 1.1]); title('toggle');
    ax3 = subplot(313); plot(tsec_rpm, RPM); title('RPM');
    linkaxes([ax1 ax2 ax3], 'x');   % sincroniza zoom/pan no eixo X
end

%% Sanity check for unwrapping
if (false)
    plot(t_ticks,'o'); hold on; grid on;
    plot(t_ticks_unwrapped,'r*');
end

