"""Visual demo for the Security Switches project. Run with python interface.py."""

import tkinter as tk

from security_switches import turnOffSwitches


BACKGROUND = "#EBE8DF"
PANEL = "#F9F7F0"
BORDER = "#D4CEC0"
TEXT = "#302F27"
MUTED = "#666459"
ACCENT = "#485941"
HOVER = "#384A34"
SECONDARY = "#E6E1D5"
SECONDARY_HOVER = "#D9D2C1"
RED = "#9A3028"
BULBS_PER_PAGE = 12
MOVES_PER_PAGE = 100
FONT = "Segoe UI"


def minimum_moves(count):
    return (1 << (count + 1)) // 3


class MoveSequence:
    def __init__(self, count):
        self.count = count
        self.moves = None
        self.total = None
        if count <= 8:
            self.total, self.moves = turnOffSwitches(count)
        elif count <= 128:
            self.total = minimum_moves(count)

    def has_move(self, step):
        if self.total is not None:
            return 1 <= step <= self.total
        # The minimum move count has exactly as many binary digits as switches.
        if step.bit_length() == self.count:
            return step <= minimum_moves(self.count)
        return 1 <= step and step.bit_length() < self.count

    def at(self, step):
        if self.moves is not None:
            return self.moves[step - 1]
        # The legal states form the reflected Gray code path. Going from rank
        # r to r - 1 flips the bit at the lowest 1 in r.
        # The starting rank alternates 1 and 0. Only its low bits can affect
        # the next move, so even a huge switch count needs no huge bit mask.
        width = min(self.count, step.bit_length() + 2)
        leading_one = (self.count - width) % 2 == 0
        starting_low_bits = (1 << (width + int(leading_one))) // 3
        rank = starting_low_bits - step + 1
        bit_index = (rank & -rank).bit_length() - 1
        return self.count - bit_index

    def total_text(self):
        if self.total is not None and self.total < 10**12:
            return f"{self.total:,}"
        return f"floor(2^{self.count + 1:,} / 3)"

    def progress(self, position):
        if self.total is not None:
            return position / self.total
        if position.bit_length() + 16 < self.count:
            return 0
        return position / minimum_moves(self.count)


def label(parent, text="", size=11, color=TEXT, bold=False, background=PANEL):
    return tk.Label(
        parent, text=text, fg=color, bg=background, anchor="w",
        font=(FONT, size, "bold" if bold else "normal"),
    )


class PillButton(tk.Canvas):
    def __init__(self, parent, text, command, width=104, primary=False):
        super().__init__(
            parent, width=width, height=40, bg=PANEL,
            highlightthickness=0, borderwidth=0, takefocus=True,
        )
        self.caption = text
        self.command = command
        self.primary = primary
        self.width = width
        self.enabled = True
        self.hovered = False
        self.focused = False
        self.bind("<Enter>", lambda event: self.set_hover(True))
        self.bind("<Leave>", lambda event: self.set_hover(False))
        self.bind("<FocusIn>", lambda event: self.set_focus(True))
        self.bind("<FocusOut>", lambda event: self.set_focus(False))
        self.bind("<ButtonRelease-1>", self.click)
        self.bind("<Return>", self.invoke)
        self.bind("<space>", self.invoke)
        self.draw()

    def set_hover(self, hovered):
        self.hovered = hovered
        self.draw()

    def set_focus(self, focused):
        self.focused = focused
        self.draw()

    def invoke(self, event=None):
        if self.enabled:
            self.command()
        return "break"

    def click(self, event):
        if 2 <= event.x <= self.width - 2 and 2 <= event.y <= 38:
            self.invoke()

    def update_button(self, *, text=None, enabled=None):
        if text is not None:
            self.caption = text
        if enabled is not None:
            self.enabled = enabled
            self.configure(takefocus=enabled)
        self.draw()

    def draw(self):
        self.delete("all")
        if not self.enabled:
            fill, ink = "#ECE9E1", "#817D72"
        elif self.primary:
            fill, ink = (HOVER if self.hovered else ACCENT), "#FFFFFF"
        else:
            fill, ink = (SECONDARY_HOVER if self.hovered else SECONDARY), TEXT
        if self.focused and self.enabled:
            self.pill(0, 40, 20, ACCENT)
        self.pill(2, 38, 18, fill)
        self.create_text(
            self.width / 2, 20, text=self.caption, fill=ink, font=(FONT, 10, "bold")
        )
        self.configure(cursor="hand2" if self.enabled else "")

    def pill(self, top, bottom, radius, fill):
        right = self.width - top
        self.create_oval(top, top, top + 2 * radius, bottom, fill=fill, outline="")
        self.create_rectangle(top + radius, top, right - radius, bottom, fill=fill, outline="")
        self.create_oval(right - 2 * radius, top, right, bottom, fill=fill, outline="")


class Bulb(tk.Canvas):
    def __init__(self, parent, number):
        super().__init__(parent, width=76, height=112, bg=PANEL, highlightthickness=0)
        self.number = number
        self.render(True, False)

    def render(self, is_on, active):
        self.delete("all")
        if is_on:
            for radius, shade in ((34, "#FAF2D7"), (29, "#FAEDBF"), (24, "#FAE6A1")):
                self.create_oval(
                    38 - radius, 36 - radius, 38 + radius, 36 + radius,
                    fill=shade, outline=""
                )
            for x1, y1, x2, y2 in ((38, 8, 38, 13), (12, 19, 16, 23), (64, 19, 60, 23),
                                   (8, 37, 13, 37), (68, 37, 63, 37)):
                self.create_line(x1, y1, x2, y2, fill="#BC8619", width=2, capstyle="round")
        glass = "#FFD452" if is_on else "#E8E5DD"
        outline = "#9B6514" if is_on else "#A49F91"
        self.create_polygon(
            31, 61, 29, 54, 24, 49, 19, 40, 19, 34, 24, 23, 32, 19, 38, 18,
            44, 19, 52, 23, 57, 34, 57, 40, 52, 49, 47, 54, 45, 61,
            fill=glass, outline=outline, width=2, smooth=True, splinesteps=20,
        )
        self.create_arc(25, 24, 47, 47, start=105, extent=70, style="arc",
                        outline="#FFF4B7" if is_on else "#FAF8F1", width=2)
        self.create_line(34, 59, 29, 38, 34, 43, 38, 38, 42, 43, 47, 38, 42, 59,
                         fill=outline, width=1.5, joinstyle="round")
        self.create_rectangle(30, 59, 46, 69, fill="#D3C8AD", outline="#746D5E")
        self.create_line(31, 63, 45, 63, fill="#8A816E")
        self.create_line(31, 66, 45, 66, fill="#8A816E")
        self.create_arc(33, 66, 43, 74, start=180, extent=180, fill="#746D5E", outline="")
        if active:
            self.create_oval(26, 77, 50, 99, fill=ACCENT, outline="")
        self.create_text(38, 88, text=str(self.number), fill="#FFFFFF" if active else TEXT,
                         font=(FONT, 10, "bold"))
        self.create_text(38, 105, text="ON" if is_on else "OFF",
                         fill="#79500E" if is_on else MUTED, font=(FONT, 8, "bold"))


class SwitchDemo:
    def __init__(self, root):
        self.root = root
        self.switch_count = 5
        self.off_switches = set()
        self.moves = None
        self.position = 0
        self.timer = None
        self.bulbs = []
        self.bulb_page = 0
        self.move_page = None

        root.title("Security Switches")
        root.configure(bg=BACKGROUND)
        root.geometry("980x710")
        root.minsize(850, 680)

        shell = tk.Frame(root, bg=BACKGROUND, padx=28, pady=22)
        shell.pack(fill="both", expand=True)
        label(shell, "Security Switches", 29, bold=True, background=BACKGROUND).pack(
            anchor="w"
        )
        label(
            shell, "Find the shortest sequence that turns every switch off.",
            color=MUTED, background=BACKGROUND,
        ).pack(anchor="w", pady=(1, 18))

        setup = self.panel(shell)
        setup.pack(fill="x", pady=(0, 14))
        label(setup, "Number of switches", bold=True).pack(side="left", padx=(0, 12))
        self.input_count = tk.Entry(
            setup, width=9, justify="center", relief="flat",
            bg=BACKGROUND, fg=TEXT, insertbackground=TEXT,
            selectbackground=ACCENT, selectforeground="#FFFFFF",
            highlightthickness=1, highlightbackground=BORDER,
            highlightcolor=ACCENT, font=(FONT, 14),
        )
        self.input_count.insert(0, "5")
        self.input_count.pack(side="left", ipady=6, padx=(0, 10))
        self.input_count.bind("<Return>", lambda event: self.solve())
        PillButton(setup, "Solve", self.solve, width=86, primary=True).pack(side="left")
        self.validation = label(setup, "Enter a positive whole number", color=MUTED)
        self.validation.pack(side="left", padx=14)

        body = tk.Frame(shell, bg=BACKGROUND)
        body.pack(fill="both", expand=True)
        body.columnconfigure(0, weight=1)
        body.rowconfigure(0, weight=1)

        board = self.panel(body)
        board.grid(row=0, column=0, sticky="nsew", padx=(0, 14))
        label(board, "Switch board", 17, bold=True).pack(anchor="w")
        label(board, "Numbered from left to right", color=MUTED).pack(
            anchor="w", pady=(2, 14)
        )
        self.grid = tk.Frame(board, bg=PANEL)
        self.grid.pack(fill="x")
        for column in range(6):
            self.grid.columnconfigure(column, weight=1, uniform="switch")
        self.event = label(board, "Press Solve to load the shortest sequence.", color=MUTED)
        self.event.pack(anchor="w", pady=(14, 0))
        self.board_navigation = tk.Frame(board, bg=PANEL)
        self.left_page = PillButton(
            self.board_navigation, "← Bulbs", lambda: self.show_bulb_page(self.bulb_page - 1)
        )
        self.left_page.pack(side="left")
        self.right_page = PillButton(
            self.board_navigation, "Bulbs →", lambda: self.show_bulb_page(self.bulb_page + 1)
        )
        self.right_page.pack(side="left", padx=(6, 10))
        self.bulb_range = label(self.board_navigation, color=MUTED, size=9)
        self.bulb_range.pack(side="left")

        summary = self.panel(body)
        summary.grid(row=0, column=1, sticky="nsew")
        label(summary, "Run summary", 17, bold=True).pack(anchor="w")
        label(summary, "Minimum moves", 10, MUTED, True).pack(anchor="w", pady=(15, 0))
        self.minimum = label(summary, "-", 29, ACCENT, True)
        self.minimum.pack(anchor="w")
        self.progress_text = label(summary, "No sequence loaded", color=MUTED)
        self.progress_text.pack(anchor="w", pady=(5, 6))
        self.progress = tk.Canvas(
            summary, width=216, height=6, bg=BORDER, highlightthickness=0
        )
        self.progress.pack(fill="x")
        self.progress_fill = self.progress.create_rectangle(
            0, 0, 0, 6, fill=ACCENT, outline=""
        )
        self.progress.bind("<Configure>", lambda event: self.draw_progress())

        label(summary, "Move sequence", bold=True).pack(anchor="w", pady=(17, 6))
        sequence_box = tk.Frame(summary, bg=BACKGROUND)
        sequence_box.pack(fill="both", expand=True)
        scrollbar = tk.Scrollbar(sequence_box)
        scrollbar.pack(side="right", fill="y")
        self.sequence = tk.Listbox(
            sequence_box, width=25, height=6, bg=BACKGROUND, fg=TEXT,
            selectbackground=ACCENT, selectforeground="#FFFFFF",
            yscrollcommand=scrollbar.set, exportselection=False,
            activestyle="none", highlightthickness=0, relief="flat",
            font=(FONT, 10), selectmode="browse",
        )
        self.sequence.pack(side="left", fill="both", expand=True, padx=5, pady=4)
        scrollbar.configure(command=self.sequence.yview)
        self.sequence.bind("<Button-1>", lambda event: "break")

        controls = self.panel(shell)
        controls.pack(fill="x", pady=(14, 0))
        self.play_button = PillButton(controls, "Play", self.play, width=90, primary=True)
        self.play_button.pack(side="left", padx=(0, 8))
        self.back_button = PillButton(controls, "Previous", self.previous_move)
        self.back_button.pack(side="left", padx=(0, 8))
        self.next_button = PillButton(controls, "Next move", self.next_move)
        self.next_button.pack(side="left")
        self.reset_button = PillButton(controls, "Reset", self.reset, width=90)
        self.reset_button.pack(side="right")

        self.build_bulbs()
        self.refresh()

    @staticmethod
    def panel(parent):
        return tk.Frame(
            parent, bg=PANEL, padx=15, pady=13,
            highlightthickness=1, highlightbackground=BORDER,
        )

    def build_bulbs(self):
        for bulb in self.bulbs:
            bulb.destroy()
        self.bulbs.clear()

        first = self.bulb_page * BULBS_PER_PAGE + 1
        last = min(first + BULBS_PER_PAGE - 1, self.switch_count)
        for index, switch in enumerate(range(first, last + 1)):
            row, column = divmod(index, 6)
            bulb = Bulb(self.grid, switch)
            bulb.grid(row=row, column=column, pady=(0, 6))
            self.bulbs.append(bulb)

        if self.switch_count > BULBS_PER_PAGE:
            self.board_navigation.pack(anchor="w", pady=(5, 0))
            self.bulb_range.configure(text=f"{first:,}–{last:,} of {self.switch_count:,}")
            self.left_page.update_button(enabled=self.bulb_page > 0)
            self.right_page.update_button(enabled=last < self.switch_count)
        else:
            self.board_navigation.pack_forget()

    def show_bulb_page(self, page):
        if 0 <= page and page * BULBS_PER_PAGE < self.switch_count:
            if page != self.bulb_page:
                self.bulb_page = page
                self.build_bulbs()
            self.refresh()

    def solve(self):
        try:
            count = int(self.input_count.get())
        except ValueError:
            count = 0
        if count < 1:
            self.validation.configure(
                text="Enter a whole number of at least 1.", fg=RED
            )
            return

        self.pause()
        self.moves = MoveSequence(count)
        self.switch_count = count
        self.off_switches.clear()
        self.position = 0
        self.bulb_page = 0
        self.move_page = None
        self.validation.configure(text="Ready", fg=MUTED)
        total = self.moves.total_text()
        self.minimum.configure(text=total, font=(FONT, 24 if len(total) < 10 else 14, "bold"))
        self.build_bulbs()
        self.refresh()

    def draw_progress(self):
        fraction = self.moves.progress(self.position) if self.moves else 0
        self.progress.coords(
            self.progress_fill, 0, 0, self.progress.winfo_width() * fraction, 6
        )

    def refresh_move_list(self):
        if self.moves is None:
            return
        page_size = len(self.moves.moves) if self.moves.moves is not None else MOVES_PER_PAGE
        first_step = (max(0, self.position - 1) // page_size) * page_size + 1
        if self.move_page != first_step:
            self.move_page = first_step
            self.sequence.delete(0, tk.END)
            for step in range(first_step, first_step + page_size):
                if not self.moves.has_move(step):
                    break
                self.sequence.insert(tk.END, f"  {step:>4}     Switch {self.moves.at(step):02d}")
        self.sequence.selection_clear(0, tk.END)
        if self.position:
            row = self.position - first_step
            self.sequence.selection_set(row)
            self.sequence.see(row)
        else:
            self.sequence.see(0)

    def can_advance(self):
        return self.moves is not None and self.moves.has_move(self.position + 1)

    def refresh(self):
        last_switch = self.moves.at(self.position) if self.position else None
        for bulb in self.bulbs:
            bulb.render(bulb.number not in self.off_switches, bulb.number == last_switch)

        self.refresh_move_list()
        can_advance = self.can_advance()
        at_end = self.moves is not None and not can_advance
        if at_end:
            message = f"Switch {last_switch} changed. All switches are off."
        elif last_switch is not None:
            new_state = "OFF" if last_switch in self.off_switches else "ON"
            message = f"Switch {last_switch} is now {new_state}."
        elif self.moves:
            message = "All switches start on. Press Play or Next move."
        else:
            message = "Press Solve to load the shortest sequence."
        self.event.configure(text=message, fg=ACCENT if at_end else MUTED)

        progress = "No sequence loaded"
        if self.moves:
            progress = f"{self.position:,} moves played"
            if self.moves.total is not None and self.moves.total < 10**12:
                progress = f"{self.position:,} / {self.moves.total:,} moves"
        self.progress_text.configure(text=progress)
        self.draw_progress()
        self.next_button.update_button(enabled=can_advance)
        self.play_button.update_button(enabled=can_advance)
        self.back_button.update_button(enabled=bool(self.position))
        self.reset_button.update_button(enabled=bool(self.position))

    def toggle(self, switch):
        if switch in self.off_switches:
            self.off_switches.remove(switch)
        else:
            self.off_switches.add(switch)

    def advance(self):
        self.position += 1
        switch = self.moves.at(self.position)
        self.toggle(switch)
        self.show_bulb_page((switch - 1) // BULBS_PER_PAGE)

    def next_move(self):
        self.pause()
        if self.can_advance():
            self.advance()

    def previous_move(self):
        self.pause()
        if self.position:
            switch = self.moves.at(self.position)
            self.position -= 1
            self.toggle(switch)
            self.show_bulb_page((switch - 1) // BULBS_PER_PAGE)

    def reset(self):
        self.pause()
        self.position = 0
        self.off_switches.clear()
        self.show_bulb_page(0)

    def pause(self):
        if self.timer is not None:
            self.root.after_cancel(self.timer)
            self.timer = None
        self.play_button.update_button(text="Play")

    def play(self):
        if self.timer is not None:
            self.pause()
        elif self.can_advance():
            self.play_button.update_button(text="Pause")
            self.play_tick()

    def play_tick(self):
        self.timer = None
        self.advance()
        if self.can_advance():
            self.timer = self.root.after(430, self.play_tick)
        else:
            self.pause()


if __name__ == "__main__":
    root = tk.Tk()
    SwitchDemo(root)
    root.mainloop()
