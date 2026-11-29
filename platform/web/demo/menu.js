// A launch's settings within the demo's limits (docs/web-assets.md), for
// ?launch=skirmish on the demo (the drive scripts' way into a game at once,
// source.js): the launcher (platform/web/launcher.cpp) reads them as
// window.__launch. Players start from the game's own main menu instead,
// whose lists the demo's limits trim (platform/web/demolimits.cpp).
//
// The values are the setup screen's own (launcher.cpp's keys): difficulty
// an index of the game's list, Hardest first; resources 0 standard to
// 3 high; speed 0 slow to 2 fast; victory a random map's kinds; teams
// 1 none, 2..5 teams 1 to 4.

export const CIVS = [
  { id: 15, name: 'Aztecs' },
  { id: 16, name: 'Mayans' },
];
const DIFFICULTIES = [
  [4, 'Easiest'], [3, 'Standard'], [2, 'Moderate'], [1, 'Hard'], [0, 'Hardest'],
];
const RESOURCES = [[0, 'Standard'], [1, 'Low'], [2, 'Medium'], [3, 'High']];
const POPULATIONS = [25, 50, 75, 100, 125, 150, 175, 200, 250, 300, 400, 500].map((n) => [n, String(n)]);
const SPEEDS = [[0, 'Slow'], [1, 'Normal'], [2, 'Fast']];
const VICTORIES = [[9, 'Standard'], [1, 'Conquest'], [7, 'Time limit'], [8, 'Score'], [11, 'Last man standing']];
// A victory's amounts, as the game's kinds list them (src/game/settings/victorytype.cpp).
const AMOUNTS = {
  7: [15000, 13000, 11000, 9000, 7000, 5000, 3000].map((n) => [n, (n / 10).toLocaleString('en') + ' years']),
  8: [14000, 13000, 12000, 11000, 10000, 9000, 8000, 7000, 6000, 5000, 4000].map((n) => [n, n.toLocaleString('en') + ' points']),
};
const TEAMS = [[1, '–'], [2, '1'], [3, '2'], [4, '3'], [5, '4']];

export const DEFAULTS = {
  players: 2, civs: [15, 16, 15, 16, 15, 16, 15, 16], teams: [1, 1, 1, 1, 1, 1, 1, 1],
  difficulty: 4, resources: 0, population: 200, speed: 1, victory: 9, amount: -1,
};

// Settings (from the menu, the URL or a kept copy) within the demo's limits:
// the launch object the launcher reads, map and data set the demo's.
export function withinLimits(settings, fixed) {
  const s = Object.assign({}, DEFAULTS, settings || {});
  const one = (value, list, fallback) => (list.some(([v]) => v === +value) ? +value : fallback);
  const players = Math.min(8, Math.max(2, +s.players || 2));
  const civs = [], teams = [];
  for (let i = 0; i < players; i++) {
    const civ = +((s.civs || [])[i]);
    civs.push(CIVS.some((c) => c.id === civ) ? civ : DEFAULTS.civs[i]);
    teams.push(one((s.teams || [])[i], TEAMS, 1));
  }
  const victory = one(s.victory, VICTORIES, 9);
  const amounts = AMOUNTS[victory];
  return Object.assign({
    players, civs, teams,
    difficulty: one(s.difficulty, DIFFICULTIES, 4),
    resources: one(s.resources, RESOURCES, 0),
    population: one(s.population, POPULATIONS, 200),
    speed: one(s.speed, SPEEDS, 1),
    victory,
    amount: amounts ? one(s.amount, amounts, amounts[0][0]) : -1,
  }, fixed);
}

// The URL's ?launch=skirmish settings (the drive scripts' and the old form's),
// as a settings object; missing ones are left out.
export function fromQuery(query) {
  const s = {};
  const num = (name, key) => { if (query.get(name) !== null && query.get(name) !== '') s[key || name] = +query.get(name); };
  const list = (name) => { if (query.get(name)) s[name] = query.get(name).split(',').map(Number); };
  num('players'); num('difficulty'); num('resources'); num('population'); num('speed'); num('victory'); num('amount');
  list('civs'); list('teams');
  return s;
}
