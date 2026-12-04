function plutoradioqpsktransmitter_init
% Creates structure sdrqpsktx in base workspace with QPSK transmitter parameters
% Originally based on plutoradioqpsktransmitter_init.m
% Modified to output 'sdrqpsktx' directly to base workspace

% General simulation parameters
sdrqpsktx.Rsym = 0.2e6;             % Symbol rate in Hz
sdrqpsktx.ModulationOrder = 2;      % QPSK
sdrqpsktx.Interpolation = 2;
sdrqpsktx.Decimation = 1;
sdrqpsktx.Tsym = 1 / sdrqpsktx.Rsym;
sdrqpsktx.Fs   = sdrqpsktx.Rsym * sdrqpsktx.Interpolation;

% Frame Specifications
MM=num2str(1:100);
[Aou, fs] = audioread('ex1_4.wav');
sound(Aou,fs)
A_sig = num2str(Aou');
%sound(Aou,fs)
% If stereo, convert to mono
% if size(Aou, 2) > 1
%     Aou = mean(Aou, 2); 
% end
sdrqpsktx.BarkerCode   = [+1 +1 +1 +1 +1 -1 -1 +1 +1 -1 +1 -1 +1 +1 +1 +1 +1 +1 -1 -1 +1 +1 -1 +1 -1 +1];
sdrqpsktx.BarkerLength = length(sdrqpsktx.BarkerCode);
sdrqpsktx.HeaderLength = sdrqpsktx.BarkerLength * 2;
sdrqpsktx.Message      = A_sig;%'My name is Mohamed';%'My name is Mohamed';%'My name is Mohamed';%A_sig; %'My name is Mohamed';
sdrqpsktx.MessageLength   = length(sdrqpsktx.Message) + 5; % 'Hello world 000\n'
sdrqpsktx.NumberOfMessage = 16;
sdrqpsktx.PayloadLength   = sdrqpsktx.NumberOfMessage * sdrqpsktx.MessageLength * 7;
sdrqpsktx.FrameSize       = (sdrqpsktx.HeaderLength + sdrqpsktx.PayloadLength) / log2(sdrqpsktx.ModulationOrder);
sdrqpsktx.FrameTime       = sdrqpsktx.Tsym * sdrqpsktx.FrameSize;

% Tx parameters
sdrqpsktx.RolloffFactor              = 0.5;
sdrqpsktx.ScramblerBase              = 2;
sdrqpsktx.ScramblerPolynomial        = [1 1 1 0 1];
sdrqpsktx.ScramblerInitialConditions = [0 0 0 0];
sdrqpsktx.RaisedCosineFilterSpan     = 10;

% Message generation
msgSet = zeros(sdrqpsktx.NumberOfMessage * sdrqpsktx.MessageLength, 1);
for msgCnt = 0 : sdrqpsktx.NumberOfMessage -1
    msgSet(msgCnt * sdrqpsktx.MessageLength + (1 : sdrqpsktx.MessageLength)) = ...
        sprintf('%s %03d\n', sdrqpsktx.Message, msgCnt);
end
fprintf('Transmitted Data: %s', char(msgSet'));
bits = de2bi(msgSet, 7, 'left-msb')';
sdrqpsktx.MessageBits = bits(:);

% PlutoSDR transmitter parameters
sdrqpsktx.PlutoCenterFrequency      = 800e6;
sdrqpsktx.PlutoGain                 = 0;
sdrqpsktx.PlutoFrontEndSampleRate   = sdrqpsktx.Fs;
sdrqpsktx.PlutoFrameLength          = sdrqpsktx.Interpolation * sdrqpsktx.FrameSize;

% Simulation time
sdrqpsktx.FrameTime = sdrqpsktx.PlutoFrameLength / sdrqpsktx.PlutoFrontEndSampleRate;
sdrqpsktx.StopTime  = 1000;

% Assign to base workspace
assignin('base', 'sdrqpsktx', sdrqpsktx);
