function plutoradioqpskreceiver_init
% Creates structure sdrqpskrx in base workspace with QPSK receiver parameters

% General simulation parameters
sdrqpskrx.Rsym = 0.2e6;
sdrqpskrx.ModulationOrder = 4;
sdrqpskrx.Interpolation = 2;
sdrqpskrx.Decimation = 1;
sdrqpskrx.Tsym = 1 / sdrqpskrx.Rsym;
sdrqpskrx.Fs = sdrqpskrx.Rsym * sdrqpskrx.Interpolation;

% Frame Specifications
MM=num2str(1:100);
[Aou, fs] = audioread('ex1_4.wav');
A_sig = num2str(Aou');
%sound(Aou,fs)
% If stereo, convert to mono
% if size(Aou, 2) > 1
%     Aou = mean(Aou, 2); 
% end
sdrqpskrx.BarkerCode = [+1 +1 +1 +1 +1 -1 -1 +1 +1 -1 +1 -1 +1 +1 +1 +1 +1 +1 -1 -1 +1 +1 -1 +1 -1 +1];
sdrqpskrx.BarkerLength = length(sdrqpskrx.BarkerCode);
sdrqpskrx.HeaderLength = sdrqpskrx.BarkerLength * 2;
sdrqpskrx.Message = A_sig;%'My name is Mohamed';%'My name is Mohamed';%'My name is Mohamed';%A_sig;%'My name is Mohamed';
sdrqpskrx.MessageLength = length(sdrqpskrx.Message) + 5;
sdrqpskrx.NumberOfMessage = 16;
sdrqpskrx.PayloadLength = sdrqpskrx.NumberOfMessage * sdrqpskrx.MessageLength * 7;
sdrqpskrx.FrameSize = (sdrqpskrx.HeaderLength + sdrqpskrx.PayloadLength) / log2(sdrqpskrx.ModulationOrder);
sdrqpskrx.FrameTime = sdrqpskrx.Tsym * sdrqpskrx.FrameSize;

% Rx parameters
sdrqpskrx.RolloffFactor = 0.5;
sdrqpskrx.ScramblerBase = 2;
sdrqpskrx.ScramblerPolynomial = [1 1 1 0 1];
sdrqpskrx.ScramblerInitialConditions = [0 0 0 0];
sdrqpskrx.RaisedCosineFilterSpan = 10;
sdrqpskrx.DesiredPower = 2;
sdrqpskrx.AveragingLength = 50;
sdrqpskrx.MaxPowerGain = 60;
sdrqpskrx.MaximumFrequencyOffset = 12.5e3;%6e3;
sdrqpskrx.PhaseRecoveryLoopBandwidth = 0.01;
sdrqpskrx.PhaseRecoveryDampingFactor = 1;
sdrqpskrx.TimingRecoveryLoopBandwidth = 0.01;
sdrqpskrx.TimingRecoveryDampingFactor = 1;

% Timing Error Detector Gain Calculation
K = 1;
A = 1/sqrt(2);
sdrqpskrx.TimingErrorDetectorGain = 2.7*2*K*A^2 + 2.7*2*K*A^2;

sdrqpskrx.PreambleDetectionThreshold = 0.8;

% Message generation and BER masks
msgSet = zeros(sdrqpskrx.NumberOfMessage * sdrqpskrx.MessageLength, 1);
for msgCnt = 0 : sdrqpskrx.NumberOfMessage -1
    msgSet(msgCnt * sdrqpskrx.MessageLength + (1 : sdrqpskrx.MessageLength)) = ...
        sprintf('%s %03d\n', sdrqpskrx.Message, msgCnt);
end
bits = de2bi(msgSet, 7, 'left-msb')';
sdrqpskrx.MessageBits = bits(:);

sdrqpskrx.BerMask = zeros(sdrqpskrx.NumberOfMessage * length(sdrqpskrx.Message) * 7, 1);
for i = 1 : sdrqpskrx.NumberOfMessage
    sdrqpskrx.BerMask((i-1) * length(sdrqpskrx.Message) * 7 + (1 : length(sdrqpskrx.Message) * 7)) = ...
        (i-1) * sdrqpskrx.MessageLength * 7 + (1 : length(sdrqpskrx.Message) * 7);
end

% PlutoSDR receiver parameters
sdrqpskrx.PlutoCenterFrequency = 915e6;
sdrqpskrx.PlutoGain = 30;
sdrqpskrx.PlutoFrontEndSampleRate = sdrqpskrx.Fs;
sdrqpskrx.PlutoFrameLength = sdrqpskrx.Interpolation * sdrqpskrx.FrameSize;

% Experiment settings
sdrqpskrx.PlutoFrameTime = sdrqpskrx.PlutoFrameLength / sdrqpskrx.PlutoFrontEndSampleRate;
sdrqpskrx.StopTime = 10;

% Assign to base workspace
assignin('base', 'sdrqpskrx', sdrqpskrx);
