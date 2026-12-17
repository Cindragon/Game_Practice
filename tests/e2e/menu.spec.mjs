import { test, expect } from '@playwright/test';
import { trackErrors, openGame, state, waitFor, press, canvasSize, highScoreKeys } from './helpers.mjs';

let errors;
test.beforeEach(async ({ page }) => {
  errors = trackErrors(page);
  await openGame(page);
});
test.afterEach(() => {
  expect(errors, 'console errors').toEqual([]);
});

test('page loads into the main menu', async ({ page }) => {
  const s = await state(page);
  expect(s.menu.items).toEqual(['Play', 'Option']);   // no "Exit" on the web
  expect(s.menu.selected).toBe(0);
  expect(await canvasSize(page)).toEqual([600, 600]);
  await expect(page.locator('#canvas')).toBeFocused();
  await expect(page.locator('.credits')).toContainText('Freepik');
});

test('game keys do not scroll the page', async ({ page }) => {
  await page.setViewportSize({ width: 800, height: 400 });   // make the page scrollable
  for (const key of ['ArrowDown', 'ArrowDown', 'Space', 'ArrowUp']) await press(page, key);
  expect(await page.evaluate(() => window.scrollY)).toBe(0);
});

test('menu navigation: game list and back', async ({ page }) => {
  await press(page, 'ArrowDown');
  await waitFor(page, (s) => s.menu.selected === 1);
  await press(page, 'ArrowDown');                              // wraps around
  await waitFor(page, (s) => s.menu.selected === 0);

  await press(page, 'Enter');
  const games = await waitFor(page, (s) => s.menu.page === 'games');
  expect(games.menu.items).toEqual(['Snake', 'Sky Hopper', 'Block Drop', 'Return']);

  await press(page, 'Escape');
  await waitFor(page, (s) => s.menu.page === 'main');

  await press(page, 'Enter');
  await waitFor(page, (s) => s.menu.page === 'games');
  await press(page, 'ArrowUp');                                // wraps to "Return"
  await waitFor(page, (s) => s.menu.selected === 3);
  await press(page, 'Enter');
  await waitFor(page, (s) => s.menu.page === 'main');

  await press(page, 'Escape');                                 // Esc on the main menu does nothing on the web
  await page.waitForTimeout(300);
  expect((await state(page)).scene).toBe('menu');
});

test('option screen: volumes, mute and restore', async ({ page }) => {
  await press(page, 'ArrowDown');
  await press(page, 'Enter');
  let s = await waitFor(page, (s) => s.menu.page === 'options');
  expect(s.menu.items).toEqual(['Music: 70%', 'Sound: 80%', 'Reset High Scores', 'Return']);

  await press(page, 'ArrowRight');
  await waitFor(page, (s) => s.menu.musicVolume === 8);
  await press(page, 'ArrowLeft');
  await press(page, 'ArrowLeft');
  s = await waitFor(page, (s) => s.menu.musicVolume === 6);
  expect(s.menu.items[0]).toBe('Music: 60%');

  await press(page, 'Enter');                                  // mute
  s = await waitFor(page, (s) => s.menu.musicVolume === 0);
  expect(s.menu.items[0]).toBe('Music: Off');
  await press(page, 'Enter');                                  // back on at the old level
  await waitFor(page, (s) => s.menu.musicVolume === 6);

  await press(page, 'ArrowDown');
  await waitFor(page, (s) => s.menu.selected === 1);
  for (let i = 0; i < 4; i++) await press(page, 'ArrowRight'); // capped at 100 %
  s = await waitFor(page, (s) => s.menu.soundVolume === 10);
  expect(s.menu.items[1]).toBe('Sound: 100%');

  await press(page, 'Escape');
  await waitFor(page, (s) => s.menu.page === 'main');
});

test('reset high scores asks first, then clears them', async ({ page }) => {
  await page.evaluate(() => {
    localStorage.setItem('gameset:Snakehscore.txt', '40');
    localStorage.setItem('gameset:Tetrishscore.txt', '120');
  });
  await press(page, 'ArrowDown');
  await press(page, 'Enter');
  await waitFor(page, (s) => s.menu.page === 'options');
  await press(page, 'ArrowDown');
  await press(page, 'ArrowDown');
  await waitFor(page, (s) => s.menu.selected === 2);

  // Answer "No" (the default): nothing is deleted.
  await press(page, 'Enter');
  let s = await waitFor(page, (s) => s.menu.page === 'confirmReset');
  expect(s.menu.confirmYes).toBe(false);
  await press(page, 'Enter');
  await waitFor(page, (s) => s.menu.page === 'options');
  expect(Object.keys(await highScoreKeys(page))).toHaveLength(2);

  // Answer "Yes".
  await press(page, 'Enter');
  await waitFor(page, (s) => s.menu.page === 'confirmReset');
  await press(page, 'ArrowRight');
  await waitFor(page, (s) => s.menu.confirmYes === true);
  await press(page, 'Enter');
  s = await waitFor(page, (s) => s.menu.page === 'options');
  expect(s.menu.message).toBe('High scores reset');
  expect(await highScoreKeys(page)).toEqual({});
});
