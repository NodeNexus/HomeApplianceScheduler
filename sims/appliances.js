// HomeApplianceScheduler.ino: one period per appliance and weekday, which may run past midnight.
const CLOCK_SPEEDS = [[1, 'Real time'], [60, '1 minute a second'], [1800, '30 minutes a second']];

export default {
  speed: (c) => c.speed,
  longestStep: 5000,
  note: 'Set a time on the page, then speed up the clock and watch the relays follow the plan.',
  controls: [
    { type: 'choice', id: 'speed', label: 'Speed of the clock', value: 1800, options: CLOCK_SPEEDS },
    { type: 'switch', id: 'rtc', label: 'Clock module connected', value: true },
  ],
  create() {
    const now = new Date();
    return {
      epoch: Math.floor(now / 1000) - now.getTimezoneOffset() * 60, clockNow: 0, relays: [false, false],
      plan: [Array.from({ length: 7 }, () => [18 * 60, 22 * 60]), Array.from({ length: 7 }, () => [22 * 60, 6 * 60])],
    };
  },
  step(s, c, dt) {
    s.epoch += dt;
    if (c.rtc) s.clockNow = s.epoch;
    const { day, minute } = parts(s.clockNow);
    s.relays = s.plan.map((week) => c.rtc && isActive(week, day, minute));
  },
  get: {
    '/api/state': (s, c) => ({ rtc: c.rtc, valid: c.rtc, ...parts(s.clockNow), relays: s.relays, plan: s.plan }),
  },
  post: {
    '/api/plan': (s, c, form) => {
      const device = Number(form.device), on = Number(form.on), off = Number(form.off), all = form.day === 'all', day = Number(form.day);
      const inDay = (value) => Number.isInteger(value) && value >= 0 && value <= 1439;
      if (![1, 2].includes(device) || !inDay(on) || !inDay(off) || !(all || (day >= 0 && day <= 6))) return [400, 'Check the appliance, day and times.'];
      for (let d = all ? 0 : day; d <= (all ? 6 : day); d++) s.plan[device - 1][d] = [on, off];
      return 'Saved.';
    },
    '/api/clock': (s, c, form) => { s.epoch = Number(form.epoch); return 'Clock set.'; },
  },
  outputs: (s) => [['Relay 1', s.relays[0]], ['Relay 2', s.relays[1]]],
};

function parts(epoch) {
  const date = new Date(epoch * 1000);
  return { day: date.getUTCDay(), minute: date.getUTCHours() * 60 + date.getUTCMinutes() };
}

export function isActive(week, day, minute) {
  const [on, off] = week[day], [lastOn, lastOff] = week[(day + 6) % 7];
  if (on < off && minute >= on && minute < off) return true;
  if (on > off && minute >= on) return true;
  return lastOn > lastOff && minute < lastOff;
}
