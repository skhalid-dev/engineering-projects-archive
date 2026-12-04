fs = 2000; % Sampling frequency of the EMG dataset in Hz
data = readmatrix('L3-7-2A.txt');

% Convert the imported EMG data into the main signal variable for processing
emg_signal = data;

N = length(emg_signal);

% Generate the time vector corresponding to the EMG samples
t = (0:N-1)/fs;

% Display the first 2 seconds of the raw EMG signal for clearer visualization
figure;
plot(t(1:2*fs), emg_signal(1:2*fs));
xlabel('Time (s)');
ylabel('Amplitude');
title('Raw EMG Signal');
grid on;

% Compute the FFT to analyze the frequency content of the raw EMG signal
FFT = fft(emg_signal);
FFT_Shift = fftshift(FFT);

% Create the frequency axis after shifting the FFT around zero frequency
f = (-N/2:N/2-1)*(fs/N);

% Calculate magnitude and phase spectra of the raw EMG signal
mag = abs(FFT_Shift)/N;
pha = angle(FFT_Shift);

figure;
subplot(2,1,1);
plot(f, mag);
xlabel('Frequency (Hz)');
ylabel('Magnitude');
title('FFT Magnitude of Raw EMG');
xlim([0 fs/2]);
grid on;

subplot(2,1,2);
plot(f, pha);
xlabel('Frequency (Hz)');
ylabel('Phase (radians)');
title('FFT Phase of Raw EMG');
grid on;

% Plot the raw EMG spectrogram to observe how frequency components vary over time
figure;
window = 512;
overlap = 384;
nfft = 1024;
spectrogram(emg_signal, window, overlap, nfft, fs, "yaxis");
title("Raw EMG Spectrogram");
%% ----------------- Notch Filter Design -----------------

fs = 2000; % Sampling frequency in Hz
F0 = 50;   % Powerline interference frequency
Q = 30;    % Quality factor controlling the notch bandwidth

% Design a narrow notch filter to suppress 50 Hz powerline interference
[b0,a0] = iirnotch(F0/(fs/2), F0/(fs/2)/Q);

% Apply zero-phase filtering to avoid phase distortion in the EMG signal
emg_signal_notch = filtfilt(b0, a0, emg_signal);

figure;
plot(t(1:2*fs), emg_signal_notch(1:2*fs));
grid on;
xlabel('Time (s)');
ylabel('Amplitude');
title('EMG Signal After Notch Filtering');

% Analyze the frequency response of the EMG signal after notch filtering
FFT_notch = fft(emg_signal_notch);
FFT_Shift_notch = fftshift(FFT_notch);
mag_notch = abs(FFT_Shift_notch)/N;
pha_notch = angle(FFT_Shift_notch);

figure;
subplot(2,1,1);
plot(f, mag_notch);
xlabel('Frequency (Hz)');
ylabel('Magnitude');
title('FFT Magnitude of Notch-Filtered EMG');
xlim([0 fs/2]);
grid on;

subplot(2,1,2);
plot(f, pha_notch);
xlabel('Frequency (Hz)');
ylabel('Phase (radians)');
title('FFT Phase of Notch-Filtered EMG');
grid on;
%% ----------------- High-Pass Filter Design -----------------

f_stop = 17; % Stopband edge frequency used to attenuate motion artifacts
f_pass = 23; % Passband edge frequency for preserving EMG activity
Rp = 2;      % Allowed passband ripple in dB
Rs = 40;     % Required stopband attenuation in dB

% Determine the minimum Butterworth filter order that satisfies the design limits
[n1, Wn1] = buttord(f_pass/(fs/2), f_stop/(fs/2), Rp, Rs);

% Design the high-pass Butterworth filter in zero-pole-gain form
[z1, p1, k1] = butter(n1, Wn1, 'high');

% Convert the filter to second-order sections for better numerical stability
[sos1, g1] = zp2sos(z1, p1, k1);

% Apply the high-pass filter to remove low-frequency drift and motion artifacts
emg_signal_HPF = filtfilt(sos1, g1, emg_signal_notch);

figure;
plot(t(1:2*fs), emg_signal_HPF(1:2*fs));
grid on;
xlabel('Time (s)');
ylabel('Amplitude');
title('EMG Signal After High-Pass Filtering');

% Evaluate the frequency spectrum after high-pass filtering
FFT_HPF = fft(emg_signal_HPF);
FFT_Shift_HPF = fftshift(FFT_HPF);
mag_HPF = abs(FFT_Shift_HPF)/N;
pha_HPF = angle(FFT_Shift_HPF);

figure;
subplot(2,1,1);
plot(f, mag_HPF);
xlabel('Frequency (Hz)');
ylabel('Magnitude');
title('FFT Magnitude of High-Pass Filtered EMG');
xlim([0 fs/2]);
grid on;

subplot(2,1,2);
plot(f, pha_HPF);
xlabel('Frequency (Hz)');
ylabel('Phase (radians)');
title('FFT Phase of High-Pass Filtered EMG');
grid on;
%% ----------------- Low-Pass Filter Design -----------------

f_pass = 120; % Passband edge selected to preserve useful EMG frequency content
f_stop = 180; % Stopband edge selected to attenuate high-frequency noise

Rp = 2;       % Allowed passband ripple in dB
Rs = 40;      % Required stopband attenuation in dB

% Determine the minimum Butterworth low-pass filter order
[n2, Wn2] = buttord(f_pass/(fs/2), f_stop/(fs/2), Rp, Rs);

% Design the low-pass Butterworth filter in zero-pole-gain form
[z2, p2, k2] = butter(n2, Wn2, 'low');

% Convert the filter to second-order sections to improve implementation stability
[sos2, g2] = zp2sos(z2, p2, k2);

% Apply the low-pass filter to reduce high-frequency noise components
emg_signal_LPF = filtfilt(sos2, g2, emg_signal_HPF);

figure;
plot(t(1:2*fs), emg_signal_LPF(1:2*fs));
grid on;
xlabel('Time (s)');
ylabel('Amplitude');
title('EMG Signal After Low-Pass Filtering');

% Compute the FFT of the fully filtered EMG signal
FFT_LPF = fft(emg_signal_LPF);
FFT_Shift_LPF = fftshift(FFT_LPF);
mag_LPF = abs(FFT_Shift_LPF)/N;
pha_LPF = angle(FFT_Shift_LPF);

figure;
subplot(2,1,1);
plot(f, mag_LPF);
xlabel('Frequency (Hz)');
ylabel('Magnitude');
title('FFT Magnitude of Low-Pass Filtered EMG');
xlim([0 fs/2]);
grid on;

subplot(2,1,2);
plot(f, pha_LPF);
xlabel('Frequency (Hz)');
ylabel('Phase (radians)');
title('FFT Phase of Low-Pass Filtered EMG');
grid on;
% Plot the clean EMG spectrogram after the cascaded filtering stages
figure;
window = 512;
overlap = 384;
nfft = 1024;
spectrogram(emg_signal_LPF, window, overlap, nfft, fs, "yaxis");
title("Filtered EMG Spectrogram");
%% ----------------- Spectral Subtraction -----------------
IS = 0.5; % Initial silence duration used for estimating the noise profile
% Apply Boll spectral subtraction to further suppress residual background noise
emg_clean = SSBoll79(emg_signal_LPF, fs, IS);
% Generate a time vector matching the length of the cleaned signal
t_clean = (0:length(emg_clean)-1)/fs;
% Compare the original raw EMG signal with the final cleaned EMG signal
figure;
plot(t(1:2*fs), emg_signal(1:2*fs), 'b');
hold on;
plot(t(1:2*fs), emg_clean(1:2*fs), 'r');
legend('Original', 'Filtered');
xlabel('Time (s)');
ylabel('Amplitude');
title('Original vs Filtered EMG');
grid on;
%% ----------------- Noise Component Analysis -----------------
% Match the signal lengths before performing comparison calculations
L = min(length(emg_signal), length(emg_clean));
x_orig  = emg_signal(1:L);
x_clean = emg_clean(1:L);
t_snr   = (0:L-1)/fs;

% Estimate the removed noise component by subtracting the cleaned signal from the original
figure;
plot(t_snr(1:min(2*fs,L)), ...
    (x_orig(1:min(2*fs,L)) - x_clean(1:min(2*fs,L))), 'k');
xlabel('Time (s)');
ylabel('Amplitude');
title('Removed Component = Original - Filtered');
grid on;

% Display the final clean EMG signal to observe muscle activation spikes clearly
figure;
plot(t(1:2.5*fs), emg_clean(1:2.5*fs), 'r');
title("Clean EMG Signal Over 2.5 Seconds");
xlabel("Time (s)");
ylabel("Amplitude (V)");

%% ----------------- SNR and PSNR Calculation -----------------
% Estimate residual noise as the difference between the original and cleaned signals
noise_est = x_orig - x_clean;

% Calculate the estimated signal-to-noise ratio after filtering
snr_est = 10*log10(sum(x_clean.^2) / sum(noise_est.^2));

% Calculate the mean squared error and peak value for PSNR estimation
mse_val = mean((x_orig - x_clean).^2);
peak_val = max(abs(x_clean));
psnr_est = 20*log10((peak_val^2) / mse_val);

fprintf('Estimated SNR  = %.4f dB\n', snr_est);
fprintf('Estimated PSNR = %.4f dB\n', psnr_est);