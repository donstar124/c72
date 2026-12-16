/*
 * snake.c - a terminal snake.
 *
 *
 * Controls: W/A/S/D or arrow keys, Q to quit.
 * After game over: R to restart, Q to quit.
 *
 * The terminal is put in cbreak mode with stty and stdin is made
 * non-blocking with fcntl, so the game can poll for key presses
 * without a preprocessor or a for loop.
 */

W 30;
H 16;
board[512];
sx[512];
sy[512];
foodx 0;
foody 0;

draw(score, len)
int score, len;
{
	extern printf, W, H, board;
	char board[];
	char line[64];
	int x, y, i;

	printf("%c[H", 27);
	y = 0;
	while (y < H) {
		i = 0;
		while (i < W) {
			line[i] = board[y * W + i];
			i++;
		}
		line[W] = '\n';
		line[W + 1] = 0;
		printf("%s", line);
		y++;
	}
	printf("SNAKE  Score: %d  Length: %d   W/A/S/D move  Q quit%c[K\n",
		score, len, 27);
	printf("%c[J", 27);
	return(0);
}

newfood()
{
	extern rand, W, H, board, foodx, foody;
	char board[];

	while (1) {
		foodx = 1 + rand() % (W - 2);
		foody = 1 + rand() % (H - 2);
		if (board[foody * W + foodx] == ' ') {
			board[foody * W + foodx] = '*';
			break;
		}
	}
	return(0);
}

main()
{
	extern printf, read, fcntl, system, usleep, rand, srand, time;
	extern draw, newfood;
	extern W, H, board, sx, sy, foodx, foody;
	char board[], sx[], sy[];
	int x, y, i, len, score, dir, want, nx, ny;
	int eating, collide, playing, quit, restart, esc;
	int ch, n, oflags, delay, tailx, taily, tx, ty;

	srand(time(0));
	/* cbreak mode: keep output postprocessing so '\n' still returns
	   to column 0.  "stty raw" would also disable opost/onlcr and
	   make the board draw as a diagonal. */
	system("stty -icanon -echo -isig");
	oflags = fcntl(0, 3, 0);
	fcntl(0, 4, oflags | 2048);
	printf("%c[?25l%c[2J", 27, 27);

	quit = 0;
	esc = 0;
	while (quit == 0) {
		/* draw the walls and blank the field */
		y = 0;
		while (y < H) {
			x = 0;
			while (x < W) {
				if ((x == 0) | (x == W - 1) |
				    (y == 0) | (y == H - 1))
					board[y * W + x] = '#';
				else
					board[y * W + x] = ' ';
				x++;
			}
			y++;
		}

		/* a three segment snake in the middle, heading right */
		len = 3;
		x = W / 2;
		y = H / 2;
		i = 0;
		while (i < len) {
			sx[i] = x - i;
			sy[i] = y;
			board[y * W + x - i] = 'o';
			i++;
		}
		board[y * W + x] = '@';
		dir = 1;
		want = 1;
		score = 0;
		delay = 180000;
		esc = 0;
		newfood();
		draw(score, len);

		playing = 1;
		while ((playing == 1) & (quit == 0)) {
			/* consume every pending key */
			while (1) {
				n = read(0, &ch, 1);
				if (n <= 0)
					break;
				if (esc == 0) {
					if ((ch == 'q') | (ch == 'Q') | (ch == 3))
						quit = 1;
					else if ((ch == 'w') | (ch == 'W'))
						want = 0;
					else if ((ch == 'd') | (ch == 'D'))
						want = 1;
					else if ((ch == 's') | (ch == 'S'))
						want = 2;
					else if ((ch == 'a') | (ch == 'A'))
						want = 3;
					else if (ch == 27)
						esc = 1;
				} else if (esc == 1) {
					if (ch == 91)
						esc = 2;
					else
						esc = 0;
				} else {
					if (ch == 65)
						want = 0;
					else if (ch == 66)
						want = 2;
					else if (ch == 67)
						want = 1;
					else if (ch == 68)
						want = 3;
					esc = 0;
				}
			}

			if (quit == 0) {
				/* accept a turn unless it reverses direction */
				if ((want != dir) &
				    (((want + 2) % 4) != dir))
					dir = want;

				nx = sx[0];
				ny = sy[0];
				if (dir == 0)
					ny = ny - 1;
				else if (dir == 1)
					nx = nx + 1;
				else if (dir == 2)
					ny = ny + 1;
				else
					nx = nx - 1;

				eating = 0;
				if ((nx == foodx) & (ny == foody))
					eating = 1;

				collide = 0;
				if ((nx <= 0) | (nx >= W - 1) |
				    (ny <= 0) | (ny >= H - 1))
					collide = 1;

				if (collide == 0) {
					i = 0;
					while (i < len) {
						tx = sx[i];
						ty = sy[i];
						if ((tx == nx) &
						    (ty == ny)) {
							if (i != len - 1)
								collide = 1;
							else if (eating)
								collide = 1;
						}
						i++;
					}
				}

				if (collide == 1) {
					playing = 0;
				} else {
					if (eating == 0) {
						tailx = sx[len - 1];
						taily = sy[len - 1];
						board[taily * W + tailx] = ' ';
					} else {
						score =+ 10;
						len =+ 1;
					}

					i = len - 1;
					while (i > 0) {
						sx[i] = sx[i - 1];
						sy[i] = sy[i - 1];
						i--;
					}
					sx[0] = nx;
					sy[0] = ny;
					board[sy[1] * W + sx[1]] = 'o';
					board[ny * W + nx] = '@';

					if (eating == 1) {
						newfood();
						delay = 180000 - score * 1000;
						if (delay < 60000)
							delay = 60000;
					}
					draw(score, len);
					usleep(delay);
				}
			}
		}

		if (quit == 0) {
			draw(score, len);
			printf("%c[31m*** GAME OVER ***%c[0m  Final score: %d   (R)estart  (Q)uit\n",
				27, 27, score);
			restart = 0;
			while ((restart == 0) & (quit == 0)) {
				while (1) {
					n = read(0, &ch, 1);
					if (n <= 0)
						break;
					if ((ch == 'r') | (ch == 'R'))
						restart = 1;
					if ((ch == 'q') | (ch == 'Q') | (ch == 3))
						quit = 1;
				}
				usleep(50000);
			}
		}
	}

	fcntl(0, 4, oflags);
	system("stty sane");
	printf("%c[?25h%c[0m", 27, 27);
	return(0);
}
