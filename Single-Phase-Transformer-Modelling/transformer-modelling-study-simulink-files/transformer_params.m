function params = transformer_params(S, VP, VS, f, Pcore, Pcopper)
%% Calculates transformer parameters from OCT and SCT using given data
% S: Rated Power (VA),  VP: Primary Voltage (V), VS: Secondary Voltage (V)
% f: Frequency (Hz),  Pcore: Core loss (W),Pcopper: Copper loss at full load (W)
%% Rated Currents and Turns Ratio
I_HV = S / VP; I_LV = S / VS; N = VP/VS;  %Primary current, Secodnary current, Turns Ratio
%% Open-Circuit Test (Primary)
Voc = VP;                  % Rated voltage
Ic = Pcore / Voc;          % Core-loss current
Rc = Voc / Ic;             % Core-loss resistance
Io = 0.03 * I_HV;          % No-load current (~3% of rated)
pf_oc = Pcore / (Voc * Io); phi = acosd(pf_oc); % PF & angle
Im = Io * sind(phi);       % Magnetizing current
Xm = Voc / Im;  Lm = Xm / (2*pi*f);  % Magnetizing reactance and inductance
%% Open-Circuit Test (Secondary referred)
Rcs = Rc / N^2; Xms = Xm / N^2; Lms = Xms / (2*pi*f); %Core loss resistace, magentiizng reactance/inductance     
%% Short-Circuit Test (Primary)
Isc = I_HV;                  % Rated current
Req = Pcopper / Isc^2;       % Equivalent resistance
Vsc = 0.4 * VP;              % Test voltage (40% of rated)
Zeq = Vsc / Isc;             % Equivalent impedance
Xeq = sqrt(Zeq^2 - Req^2); Leq = Xeq / (2*pi*f);  % Equivalent reactance and inductance
%% Short-Circuit Test (Secondary referred)
Reqs = Req / N^2; Xeqs = Xeq / N^2;  Leqs = Xeqs / (2*pi*f);%Equivalent resistance, reactance, inductance      
%% Print results
fprintf("\n===== Transformer Parameters (Primary Referred) =====\n");
fprintf("Core-loss resistance Rc:        %d ohms\n", Rc);
fprintf("Magnetizing reactance Xm:       %.0f ohms\n", Xm);
fprintf("Magnetizing inductance Lm:      %.4f H\n", Lm);
fprintf("Equivalent resistance Req:      %.4f ohms\n", Req);
fprintf("Equivalent reactance Xeq:       %.4f ohms\n", Xeq);
fprintf("Equivalent inductance Leq:       %.4f H\n", Leq);
fprintf("\n===== Transformer Parameters (Secondary Referred) =====\n");
fprintf("Core-loss resistance Rc:        %.0f ohms\n", Rcs);
fprintf("Magnetizing reactance Xm:       %.0f ohms\n", Xms);
fprintf("Magnetizing inductance Lm:      %.4f H\n", Lms);
fprintf("Equivalent resistance Req:      %.4f ohms\n", Reqs);
fprintf("Equivalent reactance Xeq:       %.4f ohms\n", Xeqs);
fprintf("Equivalent inductance Leq:       %.4f H\n", Leqs);
end






