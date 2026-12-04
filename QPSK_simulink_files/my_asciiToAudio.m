function my_asciiToAudio
    nums = str2double(u);
    fs=10000;
    yy=nums(1,:);
    y=yy';
    sound(y,fs)
    % Save as WAV file
    audiowrite('recievedaudio.wav', y, fs);
end