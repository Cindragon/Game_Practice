import { expect } from '@playwright/test';

// Collects console errors and uncaught exceptions for a page.
export function trackErrors(page) {
  const errors = [];
  page.on('console', (msg) => { if (msg.type() === 'error') errors.push(msg.text()); });
  page.on('pageerror', (err) => errors.push(String(err)));
  return errors;
}

// Opens the page, clicks "Click to play" and waits for the main menu.
export async function openGame(page) {
  await page.goto('./');
  const start = page.getByRole('button', { name: 'Click to play' });
  await expect(start).toBeVisible({ timeout: 30_000 });
  await start.click();
  await expect(start).toBeHidden();
  await waitFor(page, (s) => s.scene === 'menu' && s.menu.page === 'main');
}

// window.gameState is published by the web build every time the game's state changes.
export const state = (page) => page.evaluate(() => window.gameState);

export async function waitFor(page, predicate, timeout = 10_000) {
  let last;
  try {
    await expect.poll(async () => {
      last = await state(page);
      return last ? predicate(last) : false;
    }, { timeout, intervals: [50] }).toBe(true);   // poll often: the games keep running meanwhile
  } catch (err) {
    err.message += `\nWaited for: ${predicate}\nLast game state: ${JSON.stringify(last)}`;
    throw err;
  }
  return state(page);
}

// Resolves after the browser has drawn `count` more frames (the game runs one update per frame).
export const frames = (page, count = 2) => page.evaluate((n) => new Promise((resolve) => {
  const step = () => (--n <= 0 ? resolve() : requestAnimationFrame(step));
  requestAnimationFrame(step);
}), count);

// raylib reads the keyboard once per frame: a key pressed and released between two frames is
// never seen. So keep it down for a few frames, not just a fixed time (frames can be slow in CI).
export async function press(page, key, holdMs = 60) {
  await page.keyboard.down(key);
  await Promise.all([frames(page, 3), page.waitForTimeout(holdMs)]);
  await page.keyboard.up(key);
  await frames(page, 2);
}

export const canvasSize = (page) => page.evaluate(() => [canvas.width, canvas.height]);

// From the main menu (Play) or the game list, start the game at `index` (0 Snake, 1 Sky Hopper, 2 Block Drop).
export async function startGame(page, index, scene) {
  if ((await state(page)).menu.page === 'main') await press(page, 'Enter');
  await waitFor(page, (s) => s.scene === 'menu' && s.menu.page === 'games');
  // The list remembers the last choice, so step until the wanted game is selected.
  for (let i = 0; i < 4 && (await state(page)).menu.selected !== index; i++) await press(page, 'ArrowDown');
  await waitFor(page, (s) => s.menu.selected === index);
  await press(page, 'Enter');
  return waitFor(page, (s) => s.scene === scene);
}

export const highScoreKeys = (page) => page.evaluate(() =>
  Object.fromEntries(Object.keys(localStorage).filter((k) => k.startsWith('gameset:')).map((k) => [k, localStorage.getItem(k)])));
