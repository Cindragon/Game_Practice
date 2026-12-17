import { test, expect } from '@playwright/test';
import { trackErrors, openGame, state, waitFor, press, canvasSize, startGame, highScoreKeys } from './helpers.mjs';

let errors;
test.beforeEach(async ({ page }) => {
  errors = trackErrors(page);
  await openGame(page);
});
test.afterEach(() => {
  expect(errors, 'console errors').toEqual([]);
});

async function backToMenu(page) {
  await press(page, 'Escape');
  await waitFor(page, (s) => s.scene === 'menu' && s.menu.page === 'games');
  expect(await canvasSize(page)).toEqual([600, 600]);
}

test.describe('Snake', () => {
  test('moves, pauses, turns, dies at the wall and returns to the menu', async ({ page }) => {
    let s = await startGame(page, 0, 'Snake Game');
    expect(await canvasSize(page)).toEqual([480, 320]);
    // By the time the state is read it may already have taken a step (or eaten a food lying in its way).
    expect(s.game).toMatchObject({ paused: false, dead: false, dir: 0 });

    // It moves on its own.
    const head = s.game.head;
    await waitFor(page, (s) => s.game.head.join() !== head.join());

    // Space pauses: the head stays put.
    await press(page, 'Space');
    s = await waitFor(page, (s) => s.game.paused);
    await page.waitForTimeout(500);
    expect((await state(page)).game.head).toEqual(s.game.head);
    await press(page, 'Space');
    await waitFor(page, (s) => !s.game.paused);

    // Moving down, it cannot turn straight back up; it can turn right.
    await press(page, 'ArrowUp');
    await page.waitForTimeout(250);
    expect((await state(page)).game.dir).toBe(0);
    await press(page, 'ArrowRight');
    await waitFor(page, (s) => s.game.dir === 1);

    // Heading right with no more input, it hits the wall.
    s = await waitFor(page, (s) => s.game.dead, 15_000);
    expect(s.game.paused).toBe(false);

    await backToMenu(page);
  });
});

test.describe('Sky Hopper', () => {
  test('bounces, scores, moves sideways and saves the high score', async ({ page }) => {
    let s = await startGame(page, 1, 'Sky Hopper');
    expect(await canvasSize(page)).toEqual([400, 533]);
    expect(s.game.dead).toBe(false);

    // It starts on a platform, so it bounces and climbs instead of falling straight down.
    s = await waitFor(page, (s) => s.game.score > 0, 10_000);
    expect(s.game.dead).toBe(false);

    // Holding Left moves it left.
    const x = (await state(page)).game.x;
    await page.keyboard.down('ArrowLeft');
    await page.waitForTimeout(150);
    await page.keyboard.up('ArrowLeft');
    const moved = (await state(page)).game.x;
    expect(moved === x ? 'did not move' : 'moved').toBe('moved');

    // A new record is saved in the browser and loaded by the next round.
    s = await state(page);
    expect(s.game.highScore).toBeGreaterThan(0);
    await expect.poll(async () => Number((await highScoreKeys(page))['gameset:Doodlejumphscore.txt']))
      .toBeGreaterThan(0);

    await backToMenu(page);   // the score keeps rising until the round ends
    const saved = Number((await highScoreKeys(page))['gameset:Doodlejumphscore.txt']);
    s = await startGame(page, 1, 'Sky Hopper');
    expect(s.game.highScore).toBe(saved);
    await backToMenu(page);
  });
});

test.describe('Block Drop', () => {
  test('falls, moves, rotates, pauses, drops fast and locks pieces', async ({ page }) => {
    let s = await startGame(page, 2, 'Block Drop');
    expect(await canvasSize(page)).toEqual([600, 800]);
    expect(s.game).toMatchObject({ paused: false, dead: false, score: 0, filledCells: 0 });

    // Falls on its own; wait until it has room to rotate.
    s = await waitFor(page, (s) => s.game.y >= 3);

    await press(page, 'ArrowLeft');
    s = await waitFor(page, (n) => n.game.x === s.game.x - 1);
    await press(page, 'ArrowRight');
    s = await waitFor(page, (n) => n.game.x === s.game.x + 1);

    if (s.game.piece !== 1) {   // the O piece has a single orientation
      await press(page, 'ArrowUp');
      await waitFor(page, (n) => n.game.rotation !== s.game.rotation);
    }

    // Paused: nothing falls.
    await press(page, 'Space');
    s = await waitFor(page, (s) => s.game.paused);
    await page.waitForTimeout(800);
    expect((await state(page)).game.y).toBe(s.game.y);
    await press(page, 'ArrowLeft');                     // no moving while paused
    expect((await state(page)).game.x).toBe(s.game.x);
    await press(page, 'Space');
    await waitFor(page, (s) => !s.game.paused);

    // Holding Down drops it quickly until it locks into the field and a new piece starts.
    await page.keyboard.down('ArrowDown');
    s = await waitFor(page, (s) => s.game.filledCells === 4, 8_000);
    await page.keyboard.up('ArrowDown');
    expect(s.game.y).toBeLessThan(3);                    // the next piece is at the top

    await backToMenu(page);
  });
});
