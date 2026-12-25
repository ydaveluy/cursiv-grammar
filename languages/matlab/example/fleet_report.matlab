% Energy use of a small fleet of delivery bikes.
% The script builds synthetic ride data, cleans it, fits a consumption model
% and prints a short report. All values are made up for illustration.
clear distance energy load

global WHEEL_RADIUS VERBOSE
WHEEL_RADIUS = 0.34;
VERBOSE = 1;

gravity = 9.81;
rolling = 6.5e-3;          % rolling resistance coefficient
drag_area = 0.62;          % m^2
air_density = 1.204;
efficiency = 0.78;

names = {'north', 'harbour', 'old town', 'campus'};
masses = [32.5, 34.0, 31.8, 36.2];
rider = 75;

% One row per ride: route, distance in km, climb in m, load in kg, speed in km/h
rides = [
    1, 12.4,  85, 20.0, 18.5
    2,  8.1,  12, 35.5, 16.0
    3,  5.6,  40,  8.0, 14.2
    4, 15.3, 190, 12.5, 19.8
    1, 11.9,  80, 42.0, 17.1
    2,  9.4,  15,  5.0, 21.3
    3,  6.2,  44, 27.5, 13.6
    4, 14.8, 185, 30.0, 16.4
    1, 12.7,  90,  0.0, 22.0
    2,  7.7,  10, 18.0, 17.8
    3,  5.9,  38, 33.0, 12.9
    4, 15.9, 200,  6.5, 20.4 ];

count = size(rides, 1);
routes = rides(:, 1);
distance = rides(:, 2) * 1000;
climb = rides(:, 3);
load_mass = rides(:, 4);
speed = rides(:, 5) / 3.6;

energy = zeros(count, 1);
for i = 1:count
    total = masses(routes(i)) + rider + load_mass(i);
    energy(i) = ride_energy(total, distance(i), climb(i), speed(i), ...
                            rolling, drag_area, air_density, gravity) / efficiency;
end

watt_hours = energy / 3600;
per_km = watt_hours ./ (distance / 1000);

% Reject rides that lie far from the median.
middle = median(per_km);
spread = median(abs(per_km - middle));
keep = abs(per_km - middle) <= 3 * spread + eps;
if ~all(keep)
    fprintf('%d ride(s) marked as unusual\n', sum(~keep));
end

% Least squares: energy per km = a + b * load + c * speed^2 + d * climb rate
climb_rate = climb ./ (distance / 1000);
design = [ones(count, 1), load_mass, speed .^ 2, climb_rate];
weights = diag(double(keep));
coeff = (design' * weights * design) \ (design' * weights * per_km);
residual = per_km - design * coeff;
rms_error = sqrt(sum((keep .* residual) .^ 2) / max(sum(keep), 1));

fprintf('model: %.3f %+.4f*load %+.4f*v^2 %+.4f*climb\n', ...
        coeff(1), coeff(2), coeff(3), coeff(4));
fprintf('rms error: %.3f Wh/km\n', rms_error);

% Summary for each route.
summary = zeros(4, 3);
k = 1;
while k <= 4
    mask = routes == k & keep;
    if any(mask)
        summary(k, 1) = sum(mask);
        summary(k, 2) = mean(per_km(mask));
        summary(k, 3) = max(watt_hours(mask));
        fprintf('%-10s %2d rides, %6.2f Wh/km, worst %7.1f Wh\n', ...
                names{k}, summary(k, 1), summary(k, 2), summary(k, 3));
    elseif VERBOSE
        fprintf('%-10s no usable ride\n', names{k});
    else
        k = k + 1;
        continue;
    end
    k = k + 1;
end

% How far does one battery go on each route?
capacity = 500;            % Wh
reserve = 0.15;
usable = capacity * (1 - reserve);
ranges = usable ./ max(summary(:, 2), 1);
[sorted, order] = sort(ranges, 'descend');
for r = order'
    fprintf('%-10s range %5.1f km\n', names{r}, ranges(r));
end

% Charging schedule: greedy assignment of bikes to two chargers.
demand = [sum(watt_hours(routes == 1)), sum(watt_hours(routes == 2)), ...
          sum(watt_hours(routes == 3)), sum(watt_hours(routes == 4))];
power = 180;               % W per charger
slots = [0; 0];
plan = zeros(4, 2);
for bike = 1:4
    [earliest, charger] = min(slots);
    hours = demand(bike) / power;
    plan(bike, :) = [charger, earliest];
    slots(charger) = earliest + hours;
    if slots(charger) > 8 & VERBOSE
        fprintf('charger %d is busy for more than one night\n', charger);
        break;
    end
end

smooth = moving_average(per_km', 3);
normalise = @(x) (x - min(x)) / (max(x) - min(x) + eps);
score = normalise(smooth) * 0.7 + normalise(climb_rate') * 0.3;
fprintf('hardest ride: %d\n', find(score == max(score), 1));

figure;
subplot(2, 1, 1);
plot(1:count, per_km, 'o-', 1:count, design * coeff, 'x--');
legend('measured', 'model');
ylabel('Wh/km');
title('Consumption per ride');
subplot(2, 1, 2);
bar(ranges);
ylabel('km');
xlabel('route');

function joules = ride_energy(mass, dist, climb, speed, crr, cda, rho, g)
    % Work against rolling resistance, air drag and gravity.
    rolling_force = crr * mass * g;
    drag_force = 0.5 * rho * cda * speed ^ 2;
    joules = (rolling_force + drag_force) * dist + mass * g * climb;
    % A share of the descent energy is recovered by braking less.
    joules = joules - 0.2 * mass * g * min(climb, 50);
    if joules < 0
        joules = 0;
        return;
    end
end

function result = moving_average(values, width)
    n = numel(values);
    result = zeros(1, n);
    half = floor((width - 1) / 2);
    for j = 1:n
        first = max(1, j - half);
        last = min(n, j + half);
        result(j) = sum(values(first:last)) / (last - first + 1);
    end
end
