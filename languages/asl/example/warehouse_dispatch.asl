# Warehouse dispatch: state actions and domain operations of the picking
# and loading subsystem. Orders are released in waves, each wave is split
# into picking tasks, and picked totes travel to a dock for loading.
# Creation of a dispatch wave from the released orders
wave = create unique DISPATCH_WAVE with State = OPEN & Created = current-date & Started = current-time
wave.Line_count = 0
wave.Total_weight = 0.0
wave.Priority = priority_level
this.Open_wave_count = this.Open_wave_count + 1
{released} = find-all CUSTOMER_ORDER
{waiting} = find {released} where Status = RELEASED & Hold = FALSE ordered by Due_date
for an_order in {waiting} do
  {lines} = an_order->R2.ORDER_LINE
  line_count = countof {lines}
  breakif (wave.Line_count + line_count) > this.Max_lines_per_wave
  link an_order R7 wave
  an_order.Status = ALLOCATED
  wave.Line_count = wave.Line_count + line_count
  for a_line in {lines} do
    product = a_line->R4
    wave.Total_weight = wave.Total_weight + (a_line.Quantity * product.Unit_weight)
  endfor
endfor
if wave.Line_count = 0 then
  delete wave
  %generate DSP7:Nothing_To_Release(); to this
else
  %generate WAVE1:Wave_Built(wave.Wave_id, wave.Line_count); to wave
endif
# Splitting a wave into picking tasks, one task per storage zone
{orders} = wave->R7
{zones} = find-all STORAGE_ZONE
for a_zone in {zones} do
  task = create unique PICK_TASK with Status = PENDING & Sequence = 0
  task.Stops = 0
  link task R9 a_zone
  link task R8 wave
  for an_order in {orders} do
    {lines} = an_order->R2.ORDER_LINE
    for a_line in {lines} do
      slot = a_line->R4->R11."is stocked in"
      if slot != UNDEFINED then
        zone = slot->R12
        if zone.Name = a_zone.Name then
          link a_line R10 task
          task.Stops = task.Stops + 1
        endif
      endif
    endfor
  endfor
  if task.Stops = 0 then
    unlink task R9 a_zone
    unlink task R8 wave
    delete task
  else
    %generate PICK1:Task_Ready(a_zone.Name); to task
  endif
endfor
# A picker asks for work
picker = find-one PICKER where Badge = badge_number
if picker = UNDEFINED then
  %generate UI3:Unknown_Badge(badge_number); to this
else
  if (picker.On_break = TRUE) | (picker.Certified = FALSE) then
    %generate UI4:Picker_Not_Available(badge_number);
  else
    {open_tasks} = find PICK_TASK where Status = PENDING ordered by Priority
    found = FALSE
    for a_task in {open_tasks} do
      zone = a_task->R9
      if zone.Needs_forklift = FALSE | picker.Forklift_licence = TRUE then
        link picker R13 a_task using assignment
        assignment.Assigned_at = current-time
        a_task.Status = ASSIGNED
        found = TRUE
      endif
      breakif found = TRUE
    endfor
    if not found then
      %generate UI5:No_Work(badge_number);
    endif
  endif
endif
# Reaction to the scan of a shelf label
switch scan_result
  case MATCH
    this.Picked_quantity = this.Picked_quantity + scanned_quantity
    remaining = this.Required_quantity - this.Picked_quantity
    if remaining <= 0 then
      %generate LINE2:Line_Complete(); to this
    else
      %generate UI6:Show_Remaining(remaining);
    endif
  case WRONG_PRODUCT
    this.Error_count = this.Error_count + 1
    %generate UI7:Wrong_Product(this.Product_code);
  case EMPTY_SLOT
    slot = this->R4->R11
    slot.Quantity = 0
    %generate REPL1:Replenishment_Needed(slot.Location); to slot
  default
    %generate UI8:Unreadable_Label(); to this
endswitch
# Choosing a dock for the finished wave and timing the carrier out
{docks} = find-all LOADING_DOCK
{free_docks} = find {docks} where Occupied = FALSE & Out_of_service = FALSE ordered by Number
dock = find-one {free_docks}
if dock = UNDEFINED then
  [this.Retry_timer] = Create_Timer[]
  %generate TIM1:Set_Timer(120, DOCK3, this) ; to this.Retry_timer
else
  dock.Occupied = TRUE
  link this R15 dock
  carrier = this->R16
  [] = DOCK1:Announce_Departure[carrier.Name, dock.Number]
  [eta] = CARR1:Request_Arrival_Time[carrier]
  [timer_id] = Create_Timer[]
  %generate TIM10:Set_Absolute_Timer(this.Year, this.Month, this.Day, 17, 30, 0, DOCK4, this) ; to timer_id
endif
# Summary of the shift for the supervisor screen
define structure shift_line
  picker_name Text
  lines_done  Integer
  weight      Real
  on_time     Boolean
  finished    Time_of_Day
enddefine
{summary} is shift_line
{pickers} = find-all PICKER
for a_picker in {pickers} do
  {done} = a_picker->R13.PICK_TASK where Status = COMPLETE
  total = countof {done}
  weight = 0.0
  late = FALSE
  for a_task in {done} do
    weight = weight + a_task.Weight
    if a_task.Finished_at greater-than a_task.Due_at then
      late = TRUE
    endif
  endfor
  if total > 0 & !late then
    append [a_picker.Name, total, weight, TRUE, current-time] to {summary} ordered by picker_name
  else
    append [a_picker.Name, total, weight, FALSE, current-time] to {summary} ordered by picker_name
  endif
endfor
{ranking} = {summary} reverse ordered by lines_done
{punctual} = {summary} where on_time = TRUE & lines_done > 10
for [picker_name, lines_done, weight, {notes}] in {ranking} do
  %generate E_SUP1:Ranking_Entry(picker_name, lines_done, weight);
  for note in {notes} do
    %generate E_SUP2:Ranking_Note(note.Text);
  endfor
endfor
%generate E_SUP3:Ranking_Complete();
# Closing the wave once every task has been confirmed
{tasks} = this->R8
{unfinished} = find {tasks} where Status != COMPLETE
loop
  pending = countof {unfinished}
  breakif pending = 0
  next_task = find-one {unfinished} where Status != COMPLETE
  switch next_task.Status
    case PENDING
      %generate PICK4:Escalate(); to next_task
    case ASSIGNED
      picker = next_task->R13
      %generate PICK5:Remind(picker.Badge); to next_task
    case SUSPENDED
      next_task.Status = PENDING
      unlink this R8 next_task
  endswitch
  {unfinished} = {unfinished} not-in {tasks}
endloop
{touched_zones} = this->R8->R9
{distinct_zones} = unique {touched_zones}
{busy_zones} = find STORAGE_ZONE where Congested = TRUE
{to_review} = intersection-of {distinct_zones} and {busy_zones}
{all_zones} = union-of {distinct_zones} and {busy_zones}
{quiet_zones} = {all_zones} not-in {busy_zones}
{changed} = disunion-of {distinct_zones} and {busy_zones}
this.State = CLOSED
this.Closed = current-date
# Bridge code to the label printer
$INLINE
    label = printer.open(wave_id);
    label.line("WAVE " + wave_id);
    label.barcode(wave_id);
    printer.close(label);
$ENDINLINE
%generate TIM2:Reset_Timer(); to this.Retry_timer
