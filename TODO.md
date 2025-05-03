Got it. I’ll create a prompt that instructs the AI to audit and rewrite your existing TI-84 emulator in C, ensuring a complete and functional replication with modular architecture, UI improvements, and configuration flexibility for Linux.

I'll let you know as soon as it's ready for your review.


# TI-84 Emulator Full Rewrite Plan and Implementation

## 1. Complete TI-84 Button Functionality Emulation

Every key on the TI-84 must be implemented with its full behavior. This includes number and operation keys, as well as special keys like **2ND**, **ALPHA**, **MODE**, **PRGM**, **APPS**, **MATH**, **STAT**, **VARS**, **DEL**, **CLEAR**, **ON/OFF**, arrow keys, graphing keys, etc. The goal is that pressing any key (via keyboard or mouse click) in the emulator triggers the same effect as on a real TI-84 Plus. Key features to implement:

* **Digit and Decimal Keys (0–9, .)** – Insert the corresponding number or a decimal point at the cursor in the current input line.
* **Basic Ops (+, –, ×, ÷, ^)** – Insert the operator symbol into the expression. For example, `+` inserts a plus sign, etc. The `^` key (caret) is for exponentiation.
* **ENTER (=)** – Evaluate the current input expression and display the result, similar to pressing ENTER on the TI-84 (which acts like the equals key). After evaluation, the result should appear on the next line, right-aligned, and a new blank line is started for further input.
* **CLEAR** – Clear the current entry. If pressed on a blank line, it should clear the home screen history. (On a real TI-84, pressing CLEAR repeatedly will clear the home screen.) We will implement this by emptying the current input if not empty, or if already empty, clearing the screen buffer and resetting history.
* **DEL (Delete)** – Delete the character to the left of the cursor (like a backspace). Our code already has `handle_del_button()` which removes the char before the cursor and shifts the rest left. We will ensure this works in all contexts (home input, editing in menus, etc.).
* **ON/OFF** – The **ON** key turns the calculator on; on the TI-84 it’s also used with 2nd as “Off”. In our emulator, if the screen is on, pressing the ON button (or clicking the “OFF” label as drawn) will turn the screen off, and pressing it again turns it on (toggling `screen_on`). We maintain state so that turning the screen off preserves the current display (simulating the TI’s behavior of resuming where you left off). When off, we render a blank or dark screen (already handled in `update_screen` by the `screen_on` flag).
* **2ND (Secondary Function)** – Toggle the secondary function mode. The TI-84’s keys have blue secondary functions above them, accessible by pressing 2ND. We will implement this by maintaining a boolean `second_mode` state. Pressing 2ND (or clicking the 2ND button) will set `second_mode = true` and perhaps change the cursor indicator to an up-arrow (to mimic the TI-84’s behavior of showing an up-arrow when 2ND is active). When the next key is pressed, if `second_mode` is true, the emulator should invoke the *secondary* function of that key (and then reset `second_mode = false`). For example, on a TI-84, pressing 2ND then `^` would input the value of π (since π is the 2nd function above the ^ key). We will create a mapping for such pairs (2ND + key -> action/character). Another example: 2ND + `MODE` is actually “QUIT”, which should exit menus (equivalent to pressing \[2nd]\[MODE] to escape to the home screen).
* **ALPHA (Letter input)** – Toggle the alpha mode for typing letters. The TI-84’s letters (A-Z) are printed in green above certain keys. Pressing ALPHA causes the next key press to input the corresponding letter. We will maintain an `alpha_mode` state. When ALPHA is pressed alone, it enables letter entry for the next key (and we show an Alpha cursor indicator, e.g. an "A" icon as the TI does), then auto-disables. The user can also **lock** alpha by pressing 2ND then ALPHA (i.e. \[2nd]\[ALPHA]), which we will implement by a state `alpha_lock` that remains in alpha mode until ALPHA is pressed again. In alpha mode, keys 0-9 and others will input letters: e.g. ALPHA then `7` should input “O” (since O is in green above the 7 key). We will create a lookup table for keys to letters (mapping the key codes or button labels to the corresponding letter). For example: `ALPHA`+`Math` -> `A`, `ALPHA`+`Apps` -> `B`, ... `ALPHA`+`8` -> `P`, etc., following the TI-84 layout. Each press will add that letter to the input. If `alpha_lock` is engaged (2nd+Alpha), multiple letters can be typed in sequence until the user presses ALPHA again to exit alpha-lock.
* **MODE** – Open the Mode settings screen. The code already has an `in_mode_screen` flag and a `render_mode_screen()` that draws a Mode menu with options (Normal/Sci/Eng, Float/Integer, etc.). We will expand on this to fully implement the Mode menu. When the user presses MODE on the home screen, set `in_mode_screen = 1` and display the Mode menu. The menu options in our code need correction to match the real TI-84: e.g. “FLOAT  INTEGER” should be “Float 0 1 2 … 9” (Float and fixed decimal places). Also “SEQUENTIAL  DOT” should be “Sequential  Simul” (for graphing mode). We will fix these strings to mirror the TI-84’s mode choices. Navigation of the Mode menu is via up/down keys (already handled in `handle_key` for up/down to move `selected_option` and scrolling) and ENTER to select an option. We will implement the logic so that selecting an option actually changes the corresponding setting in the emulator:

  * Normal/Sci/Eng will control numeric notation format for results (we can format output in normal or scientific/engineering notation accordingly). For example, Sci might display answers in scientific notation with an “E”, etc.
  * Float/<n> will control how many decimal places to show in results. We can store an `output_decimal_places` variable (n, or a flag for Float meaning no fixed decimals) and use it when formatting the output (instead of always `%.2f`). **Float** means up to 10 digits or as needed, which we can implement by not trimming trailing zeros beyond significance. For simplicity, we might limit fixed formats to a reasonable range (0–9 as TI does).
  * Radian/Degree will set a flag `use_degrees` for trig calculations. Our math engine already has `use_degrees` and converts to radians accordingly for sin/cos/tan. So if the user switches to Radian, we set `use_degrees = 0`; if Degree, `use_degrees = 1`.
  * Func/Par/Pol/Seq (Graphing mode) – We can store the current graphing mode. This will affect what the `X,T,θ,n` key does (it produces X in Func mode, T in Par, θ in Pol, or n in Seq mode). We will implement the `X,T,θ,n` key such that it outputs the appropriate variable based on this mode (default Func->“X”).
  * Connected/Dot – Graph draw style. We can store this but it will only matter when implementing graphing (Connected means draw lines between plotted points, Dot means just plot points).
  * Sequential/Simul – Graph draw order. Sequential means plot functions one after the other, Simultaneous means draw all at once (used when multiple functions are enabled). We can simulate this when we draw graphs.
  * The Mode menu on TI-84 has more lines (Complex mode: Real/ a+bi/ re^θ, Full/Horiz/Graph-Table split, MathPrint/Classic, etc.). Our current menu list is shorter. We should consider adding at least **Real/Complex** setting for completeness. However, implementing complex number support might be beyond scope; we could include the menu item for display and accept only “Real” for now (or fully implement complex arithmetic if ambitious). MathPrint/Classic controls how expressions are displayed. We might stick to “Classic” input/output for simplicity (no pretty-print), but the menu can be shown without functionality. We’ll document any deviations in the README.
* **MATH** – Open the Math menu. On a TI-84, the MATH key brings up a menu of math functions (like →Frac, →Dec, numeric functions, etc.). We will create a new module (e.g., `math_menu.c`) to handle this menu. When MATH is pressed (and not in alpha/2nd mode), set a state `in_math_menu = 1` and display a list of options (we can include common items: `1:►Frac`, `2:►Dec`, `3:√(`, `4:^3√(`, `5:x√(`, etc., as found on the TI-84 MATH menu). The user can navigate with arrows and select with ENTER. Many of these functions simply insert tokens into the current input: e.g., choosing ►Frac might take an evaluated result and convert to fraction – which is complex to implement exactly. As a simpler approach, we can implement ►Frac as a command that, when executed, will convert the last answer to a fraction form (by rational approximation) and display it. This can be done in the math engine by taking the current value and computing a rational approximation. Other math menu items like `√(` just insert the `√(` symbol (or we can use a function name like `sqrt(`). We will also handle the **NUM**, **CPX**, **PRB** sub-menus under MATH (the TI-84 has these as sub-tabs). To simplify, we might put all in one list or implement basic ones from each category (e.g., factorial `!` and nPr/nCr from PRB). **Note:** If 2ND is active and MATH is pressed, that actually corresponds to the secondary function of MATH key which is **TEST** (as “Test” is printed above the MATH key in blue). So we must also implement the Test menu (logical comparisons etc.). Similarly, ALPHA+MATH might input the letter “A”. We will carefully map 2ND+MATH -> Test menu, and ALPHA+MATH -> "A". This principle applies to other keys that have alternate functions labeled.
* **APPS** – Open the Apps menu. We will create an `apps_menu.c` to simulate this. On a real TI-84, pressing APPS brings up a list of installed applications. We can hardcode a sample list of app names for realism (e.g., “Finance”, “PolySmlt2”, “PuzzPack”, etc.). Selecting an app in a real calculator launches it (some are built-in like Finance). Implementing full apps is beyond scope, but we can simulate opening an app by perhaps displaying a placeholder screen or message (or minimal functionality for a couple of example apps if desired). For example, selecting "Finance" could bring up a simple TVM solver interface for fun. At minimum, the menu should list apps and allow exiting back. This satisfies the requirement of no stub (the menu is functional even if the apps themselves are largely not implemented, we will note that clearly). The apps list can be stored in a text array and displayed similar to the Mode menu.
* **PRGM** – Open the Program menu. This one is complex because it involves the ability to create, edit, and run programs on the calculator. We will implement the following to make it functional:

  * Pressing PRGM shows a menu with three tabs: `EXEC`, `EDIT`, `NEW`. We can default to the EXEC tab which lists existing programs. The user can left/right arrow to switch tab (we detect arrow keys to change an `prgm_menu_mode` among EXEC/EDIT/NEW).
  * **EXEC**: list programs that can be executed. If none exist, show “No programs”. We can let the user select a program and press ENTER to "run" it. Running a program on TI-84 basically executes TI-BASIC code. Fully interpreting TI-BASIC is a huge task, but we can simulate by having a few fake programs predefined for demonstration. For instance, we might have a program "QUAD" that when run, prompts for coefficients and computes quadratic roots. However, implementing prompt dialogs etc. is complex. As a simpler route, when the user "runs" a program, we can display a message like "<Program output>" or implement a very limited script (we could internally map program name to a C function that does something). This way, it's not a stub – it actually does *something* – but not full TI-BASIC interpretation.
  * **EDIT**: list programs for editing. If user selects one, we enter a text-editor mode where they can see the program’s code (maybe stored as a simple text or preset). We can allow typing (with alpha keys) to modify it, but even a view-only or basic editing is a lot. At minimum, we should show the program code. We can implement a simple program editor where keys insert characters (reusing our input routine but on a separate buffer) and store it in memory. This can be basic (no syntax highlight, just plain text lines).
  * **NEW**: prompt for a new program name and then create it, then drop into the editor. We will implement a prompt where the user enters a name (using alpha mode to input letters). Once named, allocate a new program entry in memory and allow editing it.
  * We will maintain a data structure for stored programs (perhaps a simple array of structs containing name and code). This ties in with the memory management (programs take up RAM).
  * Exiting the PRGM menus: pressing **2nd+MODE (QUIT)** should close the program menu and return to home. Also, pressing CLEAR could potentially exit or back out (on TI, CLEAR often backs out of menus or clears inputs in menus).
* **VARS** – Open the Variables menu. On TI-84, VARS gives access to various variable groups (window variables, stats, etc.). We can implement a simplified VARS menu: perhaps list categories like “Window…”, “Zoom…”, “Param…”, “Statistics…”, etc. If selected, either show submenus or perform an action. For example, **Window\...** could open the window settings screen (same as pressing the WINDOW key directly, see below). **Zoom...** could list common zoom options (Zoom Standard, Zoom In, Zoom Out, etc.). To keep it functional, we might implement Zoom Standard (which sets standard window values) and maybe others as no-ops with a message. At least navigating the menu and selecting items should work (with placeholder effects if needed).
* **STAT** – Open the Statistics menu. This key usually has two functions: the primary STAT key opens the stat menu (Edit, Calc, Tests sub-menus), and the secondary (2nd+STAT) is LIST (the List menu for list operations). We will handle both:

  * Pressing STAT: bring up a menu with `Edit`, `Calc`, `Test` tabs. Within Edit, option 1 is the list editor. We likely cannot implement a full list editor UI easily, but we can simulate by allowing the user to view/edit some lists. We could store a few lists (L1, L2, etc.) as arrays of numbers. If the user selects “Edit 1\:Edit…”, we display a simple table of L1..L6 where they can move with arrows and input numbers. This is complex but would be a great feature for authenticity. If too complex, at least selecting it could display a message or simple representation of lists. The Calc menu contains things like 1-Var Stats, 2-Var Stats, regressions, etc. Implementing those math functions can be done (we could calculate mean, std dev, etc., from the list data), which would be a valuable addition to the math engine. The Tests menu has statistical tests – likely too advanced to fully implement, but listing them is possible.
  * Pressing 2ND+STAT (i.e. List menu): this is used to pull up list names or operations. We can simply have it insert list names (L1, L2, etc.) into the current expression if chosen. For instance, if the user wants to use L1 in a calculation, they press 2ND then 1 (since above 1 is L1). Actually on TI-84, L1-L6 are above the number keys 1-6 (in blue). We will implement that mapping in our 2ND logic: 2ND+1 inserts “L1”, ... 2ND+6 inserts “L6”. Similarly 2ND+7,8,9,0 correspond to other shortcuts (7->LinReg, 8->Pmt? Actually need to verify, but often 7-0 keys have certain secondary functions too). We can define some reasonable mappings or consult the TI layout.
* **Y=, WINDOW, ZOOM, TRACE, GRAPH** – These are the graphing keys in the top row below the screen:

  * **Y=**: Open the Y= function editor screen. We will implement a new state `in_y_editor` where we display a list of function slots (Y1=, Y2=, …). The user should be able to type in expressions for these functions (using the same input handling but directed into the Y= lines). For simplicity, we can allow up to 10 functions (Y1–Y0) as on the real TI-84. The UI can show each line with the equation. Navigation: up/down to move between slots; typing to insert into the current slot; pressing ENTER either moves to next slot or does nothing (since ENTER in Y= doesn’t evaluate, it just enters the equation). We also should allow selecting/deselecting a function (on TI, hitting the `=` sign on a line toggles it; or using left arrow to highlight the `=`). This is an advanced feature; we may skip toggling and assume all entered functions are active.
  * **WINDOW**: Open the Window settings screen. We will display the current graph window variables (Xmin, Xmax, Xscl, Ymin, Ymax, Yscl, Xres) and allow the user to edit them. This can be a simple form: list each variable and allow the user to move with arrow keys and edit the numeric values (similar to how the Mode menu works, but with numeric input for each field). We will keep these in a struct (or global variables) and use them when graphing.
  * **ZOOM**: Open the Zoom menu. We can list common zoom options (ZStandard, Zoom In, Zoom Out, ZoomFit, etc.). Selecting one will adjust the window variables accordingly. For instance, ZStandard sets Xmin=-10, Xmax=10, Ymin=-10, Ymax=10, Xscl=1, Yscl=1. We will implement that since it’s straightforward. Zoom In/Out could scale the window by a factor (we can implement a basic version). Other zoom options might not be necessary to fully do; we can list them for completeness.
  * **TRACE**: If a graph is currently displayed, Trace allows moving a cursor along the graph and reading off coordinates. This implies we need a graph display mode. We will implement graphing (discussed below) such that when the Graph screen is active, pressing TRACE enters a trace mode: the arrow keys then move the trace cursor to the next plotted point on a function. We can display `X=` and `Y=` values of the trace at the bottom of the screen (as the real TI does). This is a complex feature, but we can manage a basic version by computing the function values at each pixel or so. If no graph is drawn yet, TRACE might do nothing or just show the last graph.
  * **GRAPH**: Draw the graph of the functions defined in Y=. Pressing GRAPH should switch to a graphing view: clear the screen (or open a new window/canvas) and plot all active Y-functions. We will implement a simple pixel plotting using SDL: for each pixel (or a suitable resolution) across Xmin to Xmax, compute Y for each active function and plot points (or lines if Connected mode) within Ymin to Ymax. This requires mapping the math coordinates to screen coordinates. We know the window dimensions from the Window settings. We can make the graph portion of the window maybe the same area as the calculator screen (the display rectangle). Our emulator uses a text-based rendering for the calculator screen, but for graph we might draw directly to the SDL renderer. We can draw axes as well (though the TI-84 by default doesn’t draw axes unless asked – but we could for clarity). This is a significant addition, but it fulfills the “full functionality” aspect for graphing. After drawing, the state becomes `in_graph_screen = 1`. In this state, certain keys have different functions:

    * The number and letter keys might be locked out (or if pressed, maybe exit graph? On TI, pressing CLEAR while graphing stops the graph draw; pressing any key after graph drawn returns to home except arrow keys for trace). We will allow arrow keys for TRACE mode (if TRACE pressed) or perhaps left/right to cycle through functions.
    * Pressing CLEAR could return to the Y= editor or home. We can decide that pressing GRAPH again or QUIT (2nd+MODE) returns to the home screen from the graph.
* **Arrow Keys** – The arrow keys are used in various contexts: on the home screen, up/down can scroll through the history of entries/results (the TI-84 allows you to press UP to recall previous entries). We can implement a simple version of that by moving a selection through the `screen_buffer` lines when not in an input state (if we maintain a history). Our current design wraps the buffer, but we could improve it to allow scrolling through past entries. In menus (Mode, Apps, etc.), up/down navigate the menu items (already handled in Mode code). Left/right might switch tabs (e.g., in PRGM menu or STAT menu, as described above). In the graph screen, arrow keys control the trace cursor if trace mode is active, or do nothing otherwise. We must carefully route arrow key events to the correct handler based on current state (home vs menu vs graph).
* **Secondary functions** – We must also implement the secondary (2ND) functions for keys that have them:

  * For example, 2ND + **QUIT** (the 2ND label on the ON key is "OFF") actually turns the calculator off. But since we handle ON/OFF toggling separately, 2nd+ON might not be needed (the user can just press ON button to toggle). Instead, on TI-84, **2nd + OFF** is the official way to turn off. We already allow ON to toggle off, which is fine.
  * 2ND + **Math** = TEST (as mentioned, opens test menu of relational operators like =, <, >, etc.). We should implement a Test menu listing those and inserting the chosen symbol into input.
  * 2ND + **Apps** = ANGLE (brings up angle symbols like °, r, θ). We can implement a small Angle menu where user can select the degree symbol to insert, or θ. For simplicity, we might just map keys: e.g., 2nd+Apps could directly insert the `θ` character (since “θ” is above the APPS key on TI-84).
  * 2ND + **PRGM** = **DRAW** menu (draw graph primitives). This is another TI menu (for drawing lines, circles on the graph). We can stub this by at least showing a menu or acknowledging the key, though full drawing features might be too much. Possibly skip detailed draw commands.
  * 2ND + **VARS** = **LINK** (for linking calculators). We can safely skip actual link functionality. Perhaps just ignore or show a message.
  * 2ND + **STAT** = **LIST** (list ops, as discussed, or list names insertion).
  * 2ND + **DEL** = **INS** (Insert, used in editing to switch to insert mode). We could simulate an insert mode in text editing contexts if needed (e.g., in program editor or Y= editor).
  * 2ND + **0** = catalogs: Actually, the CATALOG is typically on 2ND + `0` (because the 0 key has “Catalog” above it). We should implement the **Catalog**: pressing 2nd+0 opens an alphabetical list of all commands and functions. This is a huge list on TI-84. We may not implement the entire catalog, but we can simulate a catalog with a list of available functions/commands (like a scrollable list of “Abs(, Arc(, Augment(, etc. ...”). The user could scroll and press ENTER to paste one into the current input. This is complex due to sheer number of items. As a compromise, we might include a limited catalog of common items, or omit this feature if time is short. However, the user explicitly mentioned full functionality, so a minimal catalog is recommended to avoid a missing key. We can provide an abbreviated catalog with say 10–20 entries for demonstration (ensuring the code structure can handle extension).
  * 2ND + **(+)** key = **MEM** (Memory menu) – On TI-84, pressing 2nd then the `+` key (which has "MEM" above it) opens the memory menu (for checking memory, resetting, etc.). We should implement a Memory menu to fulfill the “memory management” objective (this ties in with item 6 below). Pressing 2nd+MEM will show options like the real calculator: About, Mem Mgmt/Del, Clear Entries, etc.. We can implement:

    * **About**: display a screen with emulator version, author, and perhaps mimic the TI’s about (show TI-84 Plus, OS version, etc.).
    * **Mem Mgmt/Del**: show how much RAM and Archive is free and allow “deleting” variables/programs (we can list current variables and programs with their sizes, and allow the user to delete them which frees memory).
    * **Clear Entries**: clear the entry history (we can tie this to our screen buffer clearing).
    * **ClrAllLists**: clear all lists (if we implemented lists in STAT).
    * **Archive/UnArchive**: on TI, you can move programs/variables between RAM and Flash (Archive). We can simulate by having a flag on each program/variable if archived (meaning not accessible until unarchived). This might be too detailed; we may stub by simply toggling a status in the listing.
    * **Reset…**: allow resetting RAM or All, which basically clears memory or restores defaults. We can implement a full reset option that wipes all user data structures (like clearing variables, programs, lists) and resets modes to default. This is actually quite straightforward to do in our code by reinitializing data structures.
* **Alpha (A-lock) indicator** – We will update the display cursor to indicate alpha or 2nd mode as the real TI does. When 2ND is active waiting for a key, we’ll display an up-arrow symbol in place of the cursor (perhaps we can change the blinking underscore to a different character or color). When ALPHA is active, display an `A` or similar symbol as cursor. This gives visual feedback of the mode.
* **Ans and Entry recall** – The TI-84 has an **Ans** variable that always holds the last answer. It also allows recalling previous entries using the up arrow and an **Entry** menu (2nd+ENTER gives the “ENTRY” recall of last entry, and 2nd+Ans (which is on the (-) key) inserts “Ans”). We should implement the Ans variable in the math engine (store the result of the last calculation in a global `last_answer`). When the user presses 2ND and then the `(` key (the `(` key has “Ans” above it on TI-84), we insert “Ans” token into the expression. The math engine will recognize the token and substitute the last answer value. Similarly, pressing 2ND + ENTER (which is “ENTRY”) could retrieve the last entry typed. We can implement a small stack or list of past entries; 2nd+ENTER could cycle through them (or just recall the most recent for simplicity). The up arrow key on the home screen could also retrieve previous entries (we can use our history buffer for this).
* **Other keys**: The TI-84 has a **TRACE** secondary function on GRAPH (2nd+GRAPH is TABLE, etc.), and many others like 2nd+WINDOW = TBLSET, 2nd+Y= = STAT PLOT, etc. For completeness:

  * 2ND+Y= -> **STAT PLOT** menu (on TI, this toggles stat plots on/off). We can simulate by a simple menu of the 3 stat plots and their on/off status. Not essential, but turning them on/off could just set a flag (which we might use if graphing data sets).
  * 2ND+WINDOW -> **TblSet** (table settings for the table view). We can simulate a small menu for table start/step values.
  * 2ND+GRAPH -> **TABLE** (displays the table of function values). This is a nice feature: if the user presses TABLE, we should display a table of the defined functions for X values from Xmin in steps of ΔTbl. We can implement this: use the functions from Y= and generate a list of (X, Y1, Y2, ...) values and render them in a grid. This would require rendering text in a tabular form within the screen area. It’s doable: e.g., X in one column, Y1 in next, etc., or if only one function, just two columns. We can allow scrolling down the table with arrow keys. This significantly enhances the functionality.
  * 2ND+Up/Down: On TI, pressing 2nd+Up/Down in graph screen adjusts the graph contrast (on older models) or does nothing on newer. We might not need to simulate contrast.
  * **XTθn** key: This is the key for the variable (X or T or θ or n depending on mode). We touched on this in Mode. We will implement it to insert the correct variable symbol. Also note its secondary: 2nd+XTθn = **n/d⇔Un/d** (on newer OS, toggling fraction display mode) or on older 84+ it might have a different function. The key has multiple labels on newer models. We might skip that secondary function if too specific, or tie it into mode (MathPrint fraction setting).
  * **Sto→ (Store)**: The store key (typically printed as `STO→`) is used to assign values to variables. On TI-84, it’s the key above ON. Actually on the TI-84 Plus C Silver image, we see the **STO** key at the bottom left, label “STO►” in green above it (meaning ALPHA+STO gives something else?). Actually, it appears as `RCL` in blue above it and `STO>` in white on the key. So pressing that key normally is STO→, and 2nd + that key is RCL (recall). We **must implement variable storage** because that’s core functionality. When the user types an expression like `5→A` and presses ENTER, the calculator stores 5 in variable A. We will implement this in the math parser: detect the `→` operator (which we can represent as a token or maybe simply as an assignment symbol). We can parse an expression of the form `<expr> -> <Var>` such that it evaluates the `<expr>` then stores the result in the variable `<Var>` and also returns that result (so it gets displayed). We will create a dictionary or array for variables A-Z (26 variables), initialized to 0. Then:

    * The **STO→ key** when pressed (either via keyboard or clicking the button labeled “STO” or maybe “RCL/STO” in our UI) will insert the store symbol. We might just use the ascii arrow `→` in the input to represent store (our text rendering can handle that if the font has it, or use `->` as substitute). We can map the PC keyboard key for store if needed (maybe we’ll accept `Sto` text or use a key combination).
    * The **RCL** function (2nd + STO) can be implemented to recall a variable’s value onto the screen. On TI, pressing RCL then a var name will paste that var’s value. We can simulate by just making RCL set a mode where the next alpha key pressed will paste that variable’s value into the current input (or simpler: RCL \[X] essentially does the same as typing that variable name – since in calculation it will use its value anyway).
* **Memory Variables**: In addition to the 26 main variables, TI-84 has more types (lists L1-L6, Str1-Str0, matrices \[A]-\[J], Y1-Y0 functions, graph database, etc.). We will implement at least:

  * The 26 real variables (A-Z).
  * Maybe 6 list variables (L1-L6) as arrays of doubles (size can vary, we’ll allocate dynamically or size of 999 like TI).
  * Possibly one or two String variables for fun (Str1, Str2, just to store strings).
  * Ten Y-vars for functions (Y1-Y0, which we already handle via Y= editor).
  * Matrix variables could be complex to implement fully (we’d need matrix operations), so we might skip or just stub basic identity.
  * **Ans** as discussed.

With all the above, **every key and its 2nd/ALPHA variants will have an effect**. We will carefully test each key to ensure it performs the intended action, and no key press is ignored or left as a stub. The outcome will be an emulator where the user can, for example, press the ALPHA key, type a word using the letter keys, use 2ND to access any secondary function (like inserting a π symbol, toggling modes, etc.), perform calculations with sin/cos/tan in degrees or radians, store and recall variables, and navigate all the menu screens (mode, math, apps, etc.) just like on a real TI-84 Plus.

## 2. Modular Architecture and Source Code Refactoring

To manage this expanded functionality, the codebase will be refactored into a more modular architecture. Each major feature or component of the calculator will reside in its own source file, making the code easier to maintain and extend:

* **Core Emulator Logic**: We will keep `main.c` very minimal – just parsing command-line arguments, initializing the system, and entering the main event loop. The main loop can delegate event handling and rendering to other modules based on the current state (e.g., if in a menu, call menu handler; if on home, call home handler, etc.).
* **State Management**: Introduce a global state machine (or at least a set of flags/states) to know what mode the calculator is currently in. For example, an `enum CalculatorState { STATE_HOME, STATE_MODEMENU, STATE_MATHMENU, STATE_APPSMENU, STATE_PRGM_MENU, STATE_Y_EDITOR, STATE_GRAPH, STATE_TABLE, ... }`. We can also have a stack for states if we allow nested states (e.g. being in PRGM edit mode inside the PRGM menu).
* **SDL Rendering Engine**: The existing `sdl_engine.c` will be split. We might create a **Display module** (for handling the LCD screen drawing, text, and cursor) and an **Input/Keyboard module** for handling key events and mapping them to calculator actions. For instance:

  * `display.c/h`: functions like `display_clear()`, `display_print(x, y, text)`, `display_draw_pixel(x,y)` (for graph), managing the SDL window, renderer, and TTF font. This module will encapsulate SDL calls for drawing and presenting, so other modules can just call high-level functions (like a “draw calculator frame” or “update LCD”).
  * `keyboard.c/h`: responsible for mapping SDL events to calculator keys. For example, it can have a function `handle_key_event(SDL_Keycode key)` that translates an SDL key symbol to a calculator action (like if key is SDLK\_1 and alpha\_mode is off and second\_mode is off -> insert '1'; if second\_mode is on and key is SDLK\_1 -> insert "L1"; if alpha\_mode is on and key is SDLK\_1 -> insert appropriate letter, etc.). This could also handle the PC keyboard mappings for things like the arrow keys, Enter, etc., possibly reading a mapping table from config (for instance, map PC keys to specific calculator keys).
  * The `handle_mouse_click` function (for clicking on the on-screen buttons) could similarly be moved to `input.c` or integrated with keyboard logic. We could unify them: each on-screen button has a defined action (like "7" or "COS" or "GRAPH"), so a click can call the same function as a key press of the corresponding key. To do this, we can assign each drawn button a logical identifier and maybe store a list of buttons with their screen rectangles and assigned action. Then on a mouse click, we find which button was hit and invoke its action. This avoids duplicating logic in mouse vs key handling.
* **Menus and Features as Modules**: Each major mode or menu will be implemented in its own source file:

  * `mode_menu.c/h` – handles the Mode screen. It can contain the array of mode options (and we’ll update it with correct text) and functions to render the mode menu and handle key presses within it (up/down to move selection, enter to toggle a setting). This module will also apply the chosen settings to the global config (e.g., setting degree vs radian).
  * `math_menu.c/h` – for the MATH key menu and perhaps also the TEST (2nd+Math) menu. It will list the options and handle insertion of symbols or calling of math-engine functions like `nPr`, `►Frac`, etc.
  * `apps_menu.c/h` – for the APPS key. Simply handles listing and launching apps.
  * `prgm_menu.c/h` and possibly `prgm_edit.c/h` – the PRGM feature might be split into a menu module and an editor module for clarity. The menu module shows program list and navigation among Exec/Edit/New, and when editing is triggered, it hands off to the program editor module which manages text input for program code.
  * `vars_menu.c/h` – for the VARS key menu and submenus (though we might integrate this with some general menu code if simple).
  * `stat_menu.c/h` – for the STAT key, including the Edit/Calc/Test submenus and possibly integrating list editor and stat calculations.
  * `graph.c/h` – this can handle the graph screen and related keys (Y= editor, window settings, plotting, trace, table). Alternatively, we could have `y_editor.c`, `graph_screen.c`, `table.c` separate, but they are interrelated so one module might manage all graphing-related functionality.
  * `catalog.c/h` – if we implement the Catalog (2nd+0), this can contain the list of catalog items and a simple interface to scroll and choose one.
* **Math Engine**: The `math_engine.c` is already separate, which is good. We will extend it but keep it as the math/parse module.
* **Configuration**: Introduce `config.c/h` (discussed more in section 5) to hold global settings (current model, sound, etc.) and also to allow modules to query config (like config.selected\_model or config.radian\_mode, though radian\_mode could also be in math\_engine or mode module).
* **UI Models Abstraction**: For supporting multiple calculator models (TI-84, TI-84 Plus, TI-84 Plus SE), we will abstract the UI specifics. We might create an interface like `ui_model.h` which defines a structure of parameters for the UI:

  ```c
  typedef struct {
      const char* model_name;
      SDL_Color body_color;
      SDL_Color key_color;
      SDL_Color second_key_color;
      SDL_Color alpha_key_color;
      // ... possibly images or layout differences
      int screen_width, screen_height;
      int screen_x, screen_y;
      // etc.
  } CalculatorModel;
  ```

  Then have instances: `ti84_model`, `ti84p_model`, `ti84pse_model` with appropriate values. For example, the Plus Silver Edition might have a silver body color and maybe a slightly different screen (the TI-84 Plus C SE has a color LCD and higher resolution, but since our emulator isn’t actually emulating color screen except if we specifically target the 84+CSE, which might be too much, we likely stick to TI-84 Plus Silver *non-C* which is same resolution as TI-84). In any case, model differences are mostly cosmetic (except the CSE which had a color screen and the CE which is different architecture). The **–ui** flag can select which model to use, and we load that model’s parameters. The drawing code can use those parameters (e.g., title of the window as "TI-84 Plus Silver Edition" if that model is chosen, different key label colors: TI-84 Plus has a green ALPHA and blue 2ND, etc., which our code already does with `green_button_color` and `blue_button_color`; those can be moved into the model config).
  If needed, we can also load a background image of the calculator face for each model to make it look authentic (this could be optional and controlled by config).
* **Decoupling Logic and Rendering**: In the current code, `render_calculator()` not only draws the UI but also calls `update_screen()` which handles the LCD content. We will refactor so that the calculator's internal state (the LCD text buffer, the mode menus, etc.) can be updated independently of rendering. Each frame, the rendering module will draw according to the current state. For example, when a key is pressed that affects the calculator state, the logic module updates the state (like adds a character to `screen_buffer` or changes a mode setting) and then signals the display to redraw. This separation (MVC style) will make it easier to manage complexity.
  Specifically, the **UI layout drawing** (buttons, labels, etc.) can be static or updated only on certain events (like window resize or mode switch), whereas the **LCD content** (the calculator screen area) will update frequently (when typing, etc.). We can optimize by redrawing only the screen portion for every frame and redrawing the button layout only when needed (to reduce flicker and improve performance).
* **Event Handling**: Instead of one giant `handle_input` that covers everything, we can route events to the active module. For instance, if `in_mode_screen` is active, then key events should be handled by `mode_menu_handle_key()`, if `in_prgm_edit` then by `prgm_edit_handle_key()`, otherwise by `home_handle_key()` for the normal calculator input. We can implement this by checking state flags or have a pointer to a current state handler. We will still have a central SDL event loop (polling events) in something like `input_handle_events()`, but it will dispatch to the appropriate function. The same goes for mouse clicks – e.g., if a menu is open, clicking might select a menu item rather than insert a character.
* **Reuse and Avoiding Duplication**: With many menus that behave similarly (list of options navigable with arrows), we could create a generic menu component. For example, a `Menu` struct with an array of option strings, a current index, a function pointer callback for when an option is chosen. Then each specific menu (Mode, Math, Apps, etc.) could use the generic menu logic with its own data. This would reduce repetitive code for drawing and navigating menus. However, given time, we might keep them separate but structured similarly.
* **Header Organization**: We will ensure each module has a clear header file exposing necessary functions to other parts. For instance, `math_engine.h` (already exists) will have prototypes for expression evaluation and maybe new ones for setting variables. New modules like `graph.h` might expose `draw_graph()` or `update_graph()` etc. We should minimize global variables by grouping related state within modules (e.g., program list as static in prgm module, mode settings in a config struct, etc.). Some truly global state (like the main screen buffer, or the variable memory) can be placed in a separate module (perhaps `state.c/h` that holds the overall calculator state).
* **Library Dependencies**: We will stick to SDL2 and SDL\_ttf for graphics and text. No additional large libraries will be introduced. We may use the standard C library for data structures (e.g., `stdio`, `string.h`, `ctype.h` as needed, which we already use). If we need dynamic arrays or structures, we can either implement them or use simple static allocations sized generously to avoid dependency on something like glib.
* **Testing and Organization**: With this modular design, each part can be tested individually to some extent. For example, the math engine can be compiled and tested as a console program (feeding it expressions) separate from SDL. The program module can be tested by simulating adding/editing programs without the full UI. This modular approach will facilitate debugging and ensure each component is robust.

Overall, refactoring into modules will make the code cleaner and each source file will have a focused responsibility (e.g., graphing logic won’t be tangled with input parsing logic). The `Makefile` will be updated to compile all these modules and link them. By separating UI, input, and logic, we also pave the way for possibly swapping out the front-end (for example, one could make a CLI version that uses the math engine without SDL, just by linking the math\_engine and some core logic, demonstrating the benefit of decoupling).

## 3. UI Overhaul and Dynamic Resizing

The user interface needs to be visually overhauled to closely match a real TI-84 Plus calculator, and it should support dynamic window resizing. Our plan for the UI improvements:

&#x20;*Figure: The TI-84 Plus C Silver Edition calculator (a later color-screen model) provides a reference for key layout and design. Our emulator’s window will replicate this layout: the screen at top, a cluster of graphing keys below it, arrow keys arranged in a diamond, and colored function buttons (2ND in blue, ALPHA in green, etc.) as on the real device.*

* **Accurate Layout and Look**: We will adjust the positions, sizes, and labels of buttons to mirror the actual TI-84. The current coordinates in `render_calculator()` are somewhat ad-hoc (e.g., numbers starting at (70, 500) etc.); we will base them on the real calculator. For reference, the TI-84 has a specific arrangement:

  * The screen is centered at the top. Below the screen, there is a row of five buttons (Y=, Window, Zoom, Trace, Graph).
  * Next row: two buttons on left (2ND, MODE), then (DEL) on right? Actually, on a TI-84 Plus: top row under screen is \[Y=]\[WINDOW]\[ZOOM]\[TRACE]\[GRAPH]; next row is \[2ND]\[MODE]\[DEL]\[ALPHA]\[X,T,θ,n] (with ALPHA often placed differently on older TI-84, but on the TI-84 Plus C SE image above: 2ND (blue) on left, then ALPHA (green) on left below it, QUIT next to 2ND, MODE next to QUIT, DEL next to MODE). The image shows:

    * Second row: 2ND (blue), ALPHA (green), X,T,θ,n, STAT, at least in that image with color model (it has extra keys like “ALOCK” indicator).
    * Actually, let's use a simpler approach: We have the reference image for Plus C SE, but our emulator likely targets the classic TI-84 Plus Silver (monochrome) which has similar layout minus color screen. We can also find a TI-84 Plus layout diagram. Regardless, we ensure:

      * Arrow keys in a plus formation on right.
      * The big cluster of number keys and operations in the same arrangement (7-8-9, 4-5-6, 1-2-3, 0 . (-) similar to the code).
      * The leftmost column has keys: \[2ND], \[ALPHA], \[STAT], \[MATH], \[LOG], \[LN], \[STO→], \[ON] etc.
      * The rightmost column has \[DEL], \[CLEAR], \[ENTER] etc.
    * We will map out coordinates for each row and column carefully. Possibly define constants for key grid: e.g., key width and height (which we have), horizontal spacing, vertical spacing. Then instead of hardcoding every position, use loops or a grid to place number keys, etc. This will make it easier to adjust.
  * We will also label keys exactly as on the TI-84:

    * For example, our current code labels the key left of 7 as "log", which is correct (the LOG key). Above it in blue should be 10^ (the second function of log). We could optionally label second functions on the button face or just rely on user knowledge. Perhaps simpler: we keep just the primary label on the drawn button, but color the button differently if it's a 2ND or ALPHA function key (the physical TI uses different colors on the key printing).
    * We may incorporate a small font to draw secondary labels above keys on the UI for authenticity. This could be done by drawing smaller text at the top of a button rectangle in the respective color (blue or green). For example, draw "L1" in blue above the "1" on that button, "L2" above the "2", etc., and "sin⁻¹" above "SIN" key, etc. This would greatly increase realism. However, doing this for every key is a bit of effort; it might be worth it if time permits. At minimum, ensure all main labels are correct.
  * Key size proportions may be tweaked. Currently BUTTON\_WIDTH=40, HEIGHT=30, which might be fine at the default window size (320x640). If we allow resizing, these will scale (discussed below). We might enlarge the window default size to have more room for possibly an image background or just to make text more readable (the current LCD is only 280x130, which might hold \~16 chars by 8 lines with 18pt font, that should be okay).
* **Graphical Enhancements**: We should eliminate the simplistic grey rectangles approach and possibly draw a more calculator-like UI:

  * **Background**: We could use a background image of the calculator face (especially if user selects a specific model). For instance, a PNG of a TI-84 Plus could be overlaid and we then only render the LCD text on its screen area and maybe highlight buttons when pressed. However, using an image makes resizing tricky unless we scale the image. A simpler approach is to continue drawing vector graphics (rectangles, etc.) but improve them:

    * Draw rounded rectangles for buttons (to look more like keys).
    * Use different colors for different zones: e.g., the number keys might be white or gray, the operation keys maybe another color, the 2ND key is usually a distinct color (light blue), ALPHA is green, etc. Our code already defines some colors: purple for APPS, blue for 2ND, green for ALPHA, etc. We'll refine these to match the actual hues on the device.
    * Add text labels to keys (already doing).
    * Possibly draw a bezel around the screen area (the TI-84 has a black screen border and labels like "TI-84 Plus" above it). We can draw a title at top of window or on the calculator body. For example, in the image, "TI-84 Plus C Silver Edition" is printed on the top. For our emulator, we can simply title the SDL window with the model name, and maybe not draw the text on the screen itself.
    * The current resolution might not allow fine details, but if we increase default size (or if user enlarges window), we can show more.
* **Dynamic Resizing**: The window should be resizable and the UI elements should scale or reposition appropriately:

  * We will create the SDL window with the flag `SDL_WINDOW_RESIZABLE`. Then handle the `SDL_WINDOWEVENT_RESIZED` events. There are two strategies:

    1. **Direct Reflow**: Compute new positions and sizes for all UI elements based on the new window size. This requires scaling all coordinates (perhaps maintaining aspect ratio). For example, if the window width is doubled, we double all x coordinates and widths. We should maintain the aspect ratio of the calculator (so maybe constrain resizing proportionally, or at least use the smaller of width-scaling vs height-scaling to avoid extreme distortion). We might preserve a fixed aspect (perhaps 1:2 aspect ratio as initial 320x640 is exactly 1:2). To do this, we can letterbox/pillarbox if needed or just allow stretching; a better approach is using **logical scaling**:
    2. **Logical Resolution Scaling**: Use `SDL_RenderSetLogicalSize(renderer, base_width, base_height)` where base\_width=320, base\_height=640 (our designed resolution). This way, SDL will automatically scale our rendering to fit the window. We then don’t have to recalc positions; we draw as if on 320x640, and SDL scales it. This is the simplest solution. We would enable this on window creation. Then dynamic resizing is essentially free – the aspect ratio is maintained (if the user resizes non-proportionally, SDL may letterbox to maintain the logical aspect by default). If we want to allow arbitrary aspect, we might not want that, but since a calculator has a fixed aspect, it’s fine to maintain it.
  * Using logical size means our coordinates (like DISPLAY\_X, etc.) remain the same. We just need to ensure all drawing uses the normalized coordinate system.
  * We should also consider font scaling: if the window grows, the text (which is rendered to a surface with a given font size) will scale as a texture – it might become blurry if scaled up a lot. One way is to re-initialize TTF with a larger font size when the window is big. But SDL’s logical scaling will simply stretch the rendered text. This might be acceptable up to a point. We can document that optimal clarity is at 1x scale and some blurriness may occur when enlarged.
  * We will test resizing to ensure no glitches (some SDL\_RenderPresent calls may need adjustment, but with logical size it should just work).
* **UI Selection for Models**: As mentioned in modular section, `--ui <model>` will choose between (for example) "TI84", "TI84+ Silver". Visually:

  * **TI-84 (regular)**: would have the same layout as plus, since TI-84 Plus was essentially the same externally (the difference was internal memory and possibly the faceplate color/text). We might not differentiate these in UI except maybe the name on top.
  * **TI-84 Plus**: again similar, maybe a different label or slight coloring. The Silver Edition often has a silver top piece, and the regular plus had a black or dark gray body.
  * We can simulate the Silver Edition by giving our UI a two-tone color (silver trim). In code, we could draw a large rounded rectangle for the calculator body (silver color), and a black rectangle for the screen area and button area.
  * If we include an image for the model, that could change as well.
* **Improving Screen Display**: The current screen (LCD) is drawn as a filled grey rectangle and then text blitted onto it. To reduce flicker and better match the TI:

  * The real TI-84 has a black LCD with light text pixels (monochrome). However, the text in our case is drawn as black on grey. We might invert it to look like the real: a dark screen with lighter (maybe greenish) text. But since we use TTF text, we could choose white text on a dark gray background to mimic that **if** we want authenticity. However, the current approach of dark text on light screen is also okay (some emulator UIs do that for readability). The user specifically says "visually match a real TI-84" – a real TI-84’s screen background is not light grey; it’s more like a greenish or bluish gray with black pixels. Perhaps using black text on a greenish LCD color is fine. We could adjust the `SDL_SetRenderDrawColor(renderer, 200,200,200)` to something like (170, 215, 170) for an old-LCD look (or just keep grey).
  * We should draw a border around the screen area as on the device. Possibly even the indicators on the screen (like the mode indicators along the top of the LCD on TI-84: e.g., it shows whether it's in DEG or RAD, etc., in a status bar). In the TI-84 Plus C Silver image, the top of the LCD shows the mode settings (e.g., "NORMAL FLOAT AUTO REAL RADIAN MP"). On a real TI-84 Plus (monochrome), there's no status line always visible; instead you press MODE to see settings. However, the newer OS 2.55MP did have a top line with some info (like the battery indicator). For fun, we could show a battery indicator on the screen (like a small battery icon in the corner) if we implement battery level. Real TI-84 Plus Silver had a battery icon when low battery, and the TI-84+ CE has a permanent icon. We can add a small indicator icon drawn using SDL (just a tiny rectangle with a "tip").
* **Cursor blink**: The blinking cursor is implemented by toggling every 500ms. We will ensure this continues to work smoothly after refactoring. Possibly, we might move to using SDL timers or just the main loop time. Right now, they toggle in `toggle_cursor_blink()` called every render. That’s fine. We should verify that the blinking remains visible without flicker (the flicker might occur if the whole screen is redrawn too slowly relative to blink toggling). After performance improvements, it should be fine. If needed, we can lengthen the delay or use a different method for smoother blinking (but 500ms toggle is standard).
* **Performance**: We will address flickering by controlling the rendering flow. In the current code, each loop iteration calls `render_calculator()` which calls `update_screen()` and then does SDL\_RenderPresent twice (once possibly inside update\_screen when screen\_off). This double buffer swap could cause flicker. We will change it such that:

  * We call `SDL_RenderClear` at the start of a frame.
  * Draw everything (screen content, buttons, etc.) once.
  * Call `SDL_RenderPresent` once at the end of the frame.
  * If the mode screen or a menu is open, we might draw the base layout (buttons, etc.), then overlay the menu, then present. We have to avoid presenting twice. The code currently had `render_mode_screen()` calling `render_calculator()` then present, and then `handle_input` calls render\_calculator again. This will be fixed by the state-specific rendering mentioned: if `in_mode_screen`, we call a single function that draws both the base and the mode overlay in one pass, then present.
    By doing this, we prevent partial updates from showing and thus eliminate flicker.
* **Responsiveness**: The UI should register key presses reliably. We will ensure that the event loop doesn’t miss inputs and that holding down a key either repeats appropriately or is debounced depending on context:

  * For normal text input, SDL will emit repeated KEYDOWN events if key is held (unless we disable key repeat). We might disable repeat and handle our own repeat for arrow keys or so. But it's probably fine to leave as is; just be mindful that holding a number key could flood the input with that digit. The real TI only inputs once per press, so we might want to disable SDL keyboard repeat for text entry (or limit it).
  * Debounce mouse clicks (likely not an issue unless someone click-drags).
  * We should also possibly highlight a key when pressed (visual feedback). For example, when a button is clicked or a key pressed, we could briefly invert that button’s color or draw a border around it. This is a minor usability enhancement. We can implement it by, for instance, when a key event happens, record the key and for the next frame or two draw that button differently. But given time, this might be optional polish.
* **Multiple UI Skins**: In addition to model differences, we could allow different **themes** via the UI flag. For example `--ui TI84P` might give the plus silver look, `--ui TI84` might give a slightly different color scheme. If we wanted, `--ui TI83` could even mimic a TI-83 layout (though that’s out of scope). Since the spec only asks for TI-84 variants, we’ll stick to those. The main difference for Plus Silver might just be cosmetic (and more App slots which is internal, not UI). We’ll ensure the text "TI-84 Plus Silver Edition" appears in help or about when that model is selected, to reflect the model.
* **Font and Display**: We use DejaVuSans-Bold 18pt currently. We might consider using an LCD-like font (like a pixelated font) to mimic the calculator’s font. But that could reduce readability. Alternatively, since the TI-84’s characters were monospaced and 5x7 pixel font, we could try to simulate that by using a monospaced TTF like DejaVu Sans Mono or a TI calculator font if available. However, DejaVuSans-Bold is fine for now. We will ensure the font is packaged or the path is configurable. Possibly move the font path to config (so user can specify a font path if needed). We will also ensure to handle failure to load font gracefully (currently if font fails, it prints and returns 0).
* **Screen Lines**: Our `screen_buffer` holds up to 6 lines plus current. A real TI-84 home screen displays 8 lines of 16 characters (in normal mode). We might want to expand to 8 lines. The current MAX\_LINES=6 likely was meant as 6 lines of history + current = 7 total. We can increase MAX\_LINES to 8 or 9 to simulate the full capability. We will also adjust the font or screen size if needed so that 16 characters fit per line. Currently they measure text width to right-align results; with an 18pt font and 280px screen width, likely around 15-16 chars will fit (depending on character width). We’ll test and adjust LINE\_LENGTH (currently 256 which is fine, it’s just the buffer length per line).
  Possibly limit input length to 16 chars as well, or implement horizontal scrolling if longer (the TI-84 will scroll horizontally if an input exceeds one line). We might skip implementing horizontal scroll and just wrap or truncate input if beyond a length for now, but ideally we handle it. The manual notes it wraps to next line in Classic mode. Our buffer can handle longer, but our display might not show beyond screen width. We could simply allow wrap to next line visually (since we have multiple lines). This is complicated to do correctly; maybe we just restrict input length to, say, 40 characters to avoid too much complexity (16 visible, others typed but off-screen, which is not great).
* **Touch Ups**: Add small details like:

  * When the calculator is "off", maybe display nothing (currently we fill dark gray and return). That’s fine. Perhaps also draw "OFF" on the screen or simply a blank dark screen is okay (since the device would be blank).
  * The ON button in our UI toggles label between "ON" and "OFF" which is a bit odd (we did that to show current state). On a real TI, the ON button always says "ON". Perhaps instead of changing the label, we should keep it "ON", and just not highlight it. Or show a visual indicator of off state on screen. But toggling label is okay for clarity to user. We might keep it or perhaps remove the changing label and trust that the screen blankness indicates off.
  * The Quit function (2nd+MODE) is implemented to exit menus. We should ensure if user is deep in a menu (say editing a program) and hits 2nd+MODE, it unwinds properly (maybe all the way to home).
  * We might consider adding sound for key presses (a subtle click sound) as an option, since mention of sound toggling in config. The TI-84 doesn’t have a beeper (except the TI-82 STATS had one, and TI-83 can do tone through link port). But an audible feedback might be nice. We can add SDL\_mixer or just use SDL audio to play a small click wav. However, since minimal dependencies, we might skip sound or make it optional via config.

All these UI changes combined will make the emulator look and feel much closer to the real device. The dynamic resizing ensures it’s usable on various screen sizes and the modular approach means we can even swap out the UI if someone wanted a textual interface.

## 4. Build System Improvements

We will restructure the build system (Makefile) as requested:

* **Makefile Location**: Move the `Makefile` to the project root directory (currently it might be in a subdirectory). This means all source file paths in it should be updated accordingly.
* **Output Binary**: Ensure the compiled binary (emulator executable) is produced in the root directory (not in some `build/` subfolder unless desired). The Makefile will specify the output target (e.g., `ti84emu` or similar) and place it in `./`.
* **Source File Organization**: After refactoring into multiple modules/files, the Makefile needs to compile all `.c` files. We will list them or use a pattern like `SRC = main.c sdl_engine.c math_engine.c ...` (and add the new ones: `mode_menu.c`, `apps_menu.c`, etc.). Then compile with `$(CC) $(CFLAGS)` and link with SDL2.
* **Dependencies**: We will ensure the Makefile only requires SDL2 and SDL\_ttf as external libraries. For example:

  * Use `sdl2-config` if available for CFLAGS/LDFLAGS, or explicitly `-lSDL2 -lSDL2_ttf`.
  * We might include a check or variables for SDL include paths if needed. However, since this is a Linux-targeted project, we assume SDL2 and SDL2\_ttf are installed in standard locations.
  * No other non-standard libraries will be linked. If we do decide to add SDL\_mixer for sound, that’s another dependency (SDL\_mixer), but we likely won’t unless absolutely wanted. The requirement was minimal dependencies beyond SDL\_ttf, so probably no sound or use basic SDL audio if any.
* **Build Modes**: We can introduce common targets: `all` (default) to build, `clean` to remove objects and binary, maybe `run` to execute, etc. We should also consider a debug build option. For example, we could add a `DEBUG=1` flag that adds `-g -O0` and enables debug logs, etc. Since we have a lot of printf debugging currently in code (like in math\_engine evaluation prints), we might want to conditionally compile those. We can use a macro or compile flag to turn on verbose logging.
* **Output Artifacts**: All binaries and possibly generated object files should go to the root or a designated build directory. The user specifically said "ensure builds output to root". So likely we will just have the objects in root or in a hidden dir, but simplest is objects in root (or `Makefile` can create `obj/` but output binary in root).
* **Platform Considerations**: If targeting Linux, the Makefile will use `gcc`. We might ensure it also works on other platforms (Windows with MinGW or Mac). That might involve conditional settings for SDL (maybe using `sdl2-config` is easiest cross-platform).
* **Testing in Makefile**: Possibly add a `make test` target that runs some basic sanity tests (like running the program with `--help`).
* **Installation**: Not requested, but we could add an `install` target to copy the binary and maybe a .desktop file or icon if it were a full app. But likely unnecessary.

We will review the provided `Makefile` (if any contents) to incorporate these changes. The key is to compile all sources and link properly. Also, move any output or intermediate directory usage.

Finally, ensure to **document build instructions** in the new README. Explain any prerequisites (SDL2 dev libraries, etc.).

By cleaning up the Makefile and output location, we make it straightforward for the user to build the project (`make` in root) and get the emulator binary in the same directory.

## 5. Command-Line Interface and Configuration Management

We will introduce a flexible configuration system to manage runtime options, and implement command-line flags like `--help` and `--ui`. This involves creating a new `config.h`/`config.c` and parsing arguments in `main`.

* **Config Module**: The `config.h` will define a struct or set of variables that hold configuration options, for example:

  ```c
  typedef struct {
      int model;        // 0 = TI-84, 1 = TI-84+, 2 = TI-84+ SE
      int enable_sound; // e.g., 0/1 for key click sounds
      int enable_battery_sim; // whether to simulate battery drain
      // ... other options like initial battery level, etc.
  } EmulatorConfig;
  ```

  and an extern instance `extern EmulatorConfig config;`.
  The `config.c` will define `EmulatorConfig config` with default values. It will also provide a function `parse_args(int argc, char* argv[])` that sets options according to flags, and `print_help()` to output usage info.
* **`--help` Flag**: When the program is run with `--help`, we will display a comprehensive usage message and then exit. This help text should explain available flags and possibly a brief overview of how to use the emulator. For example:

  ```
  Usage: ti84emu [--ui <model>] [--sound] [--no-battery] [--help]
    --ui <model>    Select calculator model: "TI-84", "TI-84+",
                    or "TI-84+SE". Defaults to "TI-84+".
    --sound         Enable key click sounds.
    --no-battery    Disable battery simulation (battery never dies).
    --help          Show this help message.

  This emulator replicates a TI-84 Plus graphing calculator. 
  Keys: Use 0-9 for digits, + - * / for operations, Enter for ENTER, 
  arrow keys for navigation. Use A-Z keys in Alpha mode to input letters. 
  Press ESC to simulate [QUIT] (2nd+MODE) and F1-F5 for graphing keys Y=,WINDOW,ZOOM,TRACE,GRAPH etc.
  See README.md or TI-84 Plus Guidebook for full usage details.
  ```

  We will include references in the help where appropriate. The user requested referencing real TI-84 documentation in the help output. We can add a line like: *"For detailed calculator functionality, see the official TI-84 Plus Guidebook."* (This line number reference is from the PDF where it describes turning on the calculator, but we just want to point to official docs in general). We can also mention the key combo for turning off (2nd + ON) and others. However, help should be succinct; we will likely point to the README for exhaustive info.
* **`--ui <model>` Flag**: This will set the UI model. We can accept values like `TI-84`, `TI-84+`, `TI-84+SE` (case-insensitive possibly). We map those to an enum or int as above and later use it to pick the `CalculatorModel` config (as described in section 2). For instance, default could be TI-84 Plus (since that’s common). If the user chooses `TI-84+SE`, we might set config.model = 2 which we know corresponds to Silver Edition, and later use that to tweak memory sizes and color theme.
  We will implement parsing by simply checking the argv strings. Since we have a small number of flags, we might not need a full getopt loop, but it’s straightforward to implement:

  ```c
  for(int i=1; i<argc; ++i) {
      if(strcmp(argv[i], "--help")==0) {
         print_help();
         exit(0);
      } else if(strcmp(argv[i], "--ui")==0) {
         if(i+1 < argc) {
             set_model_by_name(argv[i+1]);
             i++;
         } else {
             fprintf(stderr, "--ui requires an argument (TI-84, TI-84+, TI-84+SE)\n");
         }
      } else if(strcmp(argv[i], "--sound")==0) {
         config.enable_sound = 1;
      } else if(strcmp(argv[i], "--no-battery")==0) {
         config.enable_battery_sim = 0;
      } else {
         printf("Unknown option: %s\n", argv[i]);
         print_help();
         exit(1);
      }
  }
  ```

  Something like that.
* **Runtime toggling**: The spec mentions the config should support runtime toggling of options (like model selection, UI, sound, memory model, etc.). This is interesting – it implies maybe the user can switch models or toggle features without restarting the program. Possibly via some in-emulator menu. For example, a "Settings" menu or using the mode menu or a special key combination to open a config menu. This could be a nice addition: We could designate, say, a hidden key (maybe F12 or so) to open an emulator settings dialog (with options to flip a sound toggle or battery level). However, this is not strictly standard calculator behavior, so it would be a special feature. We might implement a simple one: for instance, pressing **F11** could simulate replacing the battery (reset battery level to 100%), pressing **F10** toggles sound on/off. These would be undocumented or in README. But since asked, we might integrate it as an "Easter egg" or in the help.
  At minimum, the config values can be changed by code at runtime (they're global), but not many would logically change while running (except battery which naturally changes).
* **Sound Option**: If `enable_sound` is on, we will play a short click sound on each keypress. We will either generate a simple tone or load a WAV of a click. Without SDL\_mixer, we can use SDL2’s audio subsystem. But that’s an overhead; an easier hack: we could maybe use the PC speaker via beep, but that’s not portable. Perhaps we skip actual implementation due to dependency constraint, and mark it as a future expansion. The config flag can exist, and if enabled, we simply print "beep" in console or something as a placeholder, unless we decide to integrate at least a simple tone generator.
* **Memory model option**: The mention of “memory model” toggling might refer to switching between TI-84 Plus and Silver Edition memory sizes. If so, that overlaps with the model selection (since those have different memory). Alternatively, could refer to using different memory allocation strategies. More likely it’s about the size difference: TI-84+ has \~480KB Archive, TI-84+ SE has 1.5MB Archive. We will tie this to the model choice: config.model will determine how much memory we simulate. If needed, we can allow an override flag like `--ram 24K --archive 1500K` but that’s overkill. Not requested explicitly, so skip.
* **Battery options**: We can have `--battery <level>` or `--no-battery`. The spec explicitly says make memory and battery systems configurable. Possibly through config file or CLI. We introduced `--no-battery` above to disable the simulation (meaning battery stays full). We could also have `--battery-start <percent>` to set initial battery. By default, we might start at 100%. The simulation of battery (discussed in next section) will gradually lower it.
* **Help references**: We should include in the help or documentation reference to the official TI-84 usage. Perhaps note that `[2nd][MODE] = Quit (back to home):contentReference[oaicite:32]{index=32}, [ALPHA] for letters:contentReference[oaicite:33]{index=33}, etc.`, but the help might not go into that detail. The README can have a section referencing the TI guidebook.
* **Configuration File**: The prompt doesn’t explicitly ask for a config file (just a config module), so CLI flags may suffice. If we wanted, we could allow reading a config from a file (like `.ti84emuconfig` or similar) for default settings (e.g., always start with model X). That might be beyond scope; we’ll stick to CLI and internal defaults.

In summary, the `config.c` will centralize these options and make it easy to add more. It will also allow other parts of code to query settings (like `if(config.enable_battery_sim) { ... }`). By implementing `--help` and `--ui` properly, we ensure the user can easily get info and switch models. The help message will clearly acknowledge Texas Instruments documentation so the user understands the reference.

We will thoroughly test argument parsing to make sure no conflicts (e.g., combining flags, unknown flags handled, etc.).

## 6. Simulated Memory and Battery Features

To add a touch of realism and fun, we will simulate the calculator’s memory management and battery life:

* **Memory Management Simulation**: The TI-84 Plus retains data in RAM and Archive (flash memory). We will emulate this by managing our own storage of variables, programs, etc., with size limits reflecting the TI-84:

  * According to TI documentation, the TI-84 Plus has 24KB of user RAM and \~480KB of Archive (Flash), while the Silver Edition has 1.5MB Archive. We will set our emulator’s “memory” limits similarly. For example, in config for TI-84+ model: `ram_size = 24 * 1024` and `archive_size = 491520` (approx 480KB). For Silver, `archive_size = 1572864` (\~1.5MB). We might not literally allocate that much, but we will track usage.
  * We will create structures to represent stored items in memory:

    * Variables (A-Z, each just 8 bytes double value, negligible size).
    * Lists (L1-L6, can have multiple elements; we decide a max length or allocate dynamically; their sizes count towards RAM).
    * Programs (we’ll store program code as text in RAM when created/edited. We define that new programs by default reside in RAM; the user can “Archive” them via the Memory menu which would mark them as archived and count them against Archive memory instead, freeing RAM).
    * Perhaps other: matrices, pic/graphs, etc., but can be omitted or stubbed.
  * The memory menu (from pressing 2nd+MEM) will allow viewing memory usage and deleting items. For example:

    * We can compute used RAM = size of all variables and data in RAM, and free RAM = ram\_size - used.
    * Same for Archive.
    * In the memory management menu (Mem Mgmt/Del), TI allows the user to select categories (All, Programs, Apps, etc.). We can simplify: show a list of all user data with their sizes and an option to delete. If delete, remove the item and free memory.
    * **Constant Memory**: The TI-84 retains memory through power off via battery backup. Our emulator can just keep all data in memory until the program exits (unless user “resets”). We won't wipe memory on turning "off" (just like the TI keeps it).
  * We should implement at least the "Reset" options:

    * Reset RAM: clears all user RAM data (variables, programs in RAM).
    * Reset Archive: clears archived data.
    * Reset All: clears everything (like a factory reset).
      These can be menu options in Reset... as in the TI mem menu.
  * **Storing Data**: Our math engine will interface with this memory simulation:

    * When a user does `5→A`, we set variable A’s value = 5 (store in a array var\['A'-'A']=5). We should mark that as using some memory (though a single var is trivial size).
    * If a user creates a program, that string is stored (taking bytes equal to its length).
    * Lists and other structures have sizes.
  * We can sum up sizes easily. (We might not simulate memory fragmentation; assume simple summation of usage is fine.)
  * If memory is “full” (e.g., user tries to create a program that would exceed 24KB RAM), we should throw a "Memory Error" as the real TI would. This can be handled by checking before allocation and maybe printing an error message on the calculator screen (TI would show "ERR: MEMORY" on a popup, but we can just print an error line).
  * **App Slots**: The doc mention app slots (for Flash Apps) – TI-84+ can hold up to 30 apps in 480KB, Silver up to 94 in 1.5MB. We are not actually dealing with real app binaries, but our APPS menu entries could be seen as those apps. We might pretend each listed app occupies one slot (and some bytes). For fun, we could deduct some archive memory per app listed to simulate they are installed. Or just ignore that detail.
* **Battery Simulation**: We add a simulated battery level that drains over time or usage:

  * Represent battery percentage (0-100%). Start at 100% unless configured otherwise.
  * Battery drain triggers: The TI-84’s batteries last quite a while, but since this is for fun, we can speed up the drain. Options:

    * Drain per key press (e.g., each button press uses a tiny fraction).
    * Drain per time (if the emulator is left running).
    * Heavy operations (graphing or long computations) could drain more.
    * For simplicity, maybe decrement 1% every few minutes of runtime or after a certain number of operations.
  * We will implement a timer in the main loop: e.g., use SDL\_GetTicks to every so often (say 60 seconds) decrement battery by 1. Or tie it to the delay: we have a 100ms delay per loop now, 10 loops = 1s, so 600 loops \~ 1 min, so decrement after 600 iterations for example.
  * When battery % falls below, say, 20%, we can display a low battery warning. Real TI-84 shows a message when turned on if battery was low. We can simulate that by, when battery crosses threshold, adding a message on screen: maybe simulate the TI “low battery” dialog. Alternatively, simply draw a battery indicator that changes color (green -> yellow -> red).
  * Possibly, if battery goes to 0, we could automatically “shutdown” the calculator (turn off and require "replacing battery"). But that might annoy the user. Perhaps instead, when <= 0, we just stop decrementing and consider it effectively dead until user "replaces" battery.
  * Replacing battery could be simulated by a menu option or key (maybe if user resets the emulator or through memory reset? On TI, changing batteries retains memory if done quickly thanks to backup battery. In our case, we can just allow pressing some key to reset battery to 100).
  * We can also output the battery % in the title bar of the SDL window or as part of an about screen, but a small icon on the calc screen would be neat. The TI-84 Plus CSE/CE have an icon; older TI-84+ didn’t except at low battery. We might show an icon only at low battery to mimic that behavior.
  * Make battery simulation optional via config (some may not want it). We have `enable_battery_sim`; if false, battery stays at 100% and no warnings.
* **Integration**:

  * In the main loop or a dedicated `battery_update()` function, handle decrement and check thresholds.
  * Possibly tie battery level to performance: e.g., if battery is “low”, maybe slow down CPU (the TI sometimes has subtle behavior when battery is low, like the contrast or performance, but probably not noticeable. This is overkill to simulate).
  * When battery is low and user tries to do certain things, TI might show a warning (like not allowing OS updates if low, per manual). We could display a warning if user tries to archive/unarchive when battery is critically low (since on TI, flash writes with low battery are prevented). But this is a deep cut detail. We can simply show a warning message once and not restrict features.
* **Fun Factor**: These simulations are partly for fun. We should make sure they don’t interfere with actual calculator usage in an unmanageable way. For example, draining battery too fast could interrupt a session. So we will calibrate it not to drain overly quickly. Perhaps by default, battery lasts a long time (only drains 1% per few minutes of active use).
* **Persistence**: If we wanted to be fancy, we could save memory and battery state to a file so that closing and reopening the emulator keeps your programs and battery level (like a real calc retains memory until battery removal). This could be an optional feature. It wasn’t asked, but since “Constant Memory” was mentioned, we might simulate it across sessions by saving state. However, implementing file save is straightforward: write our variables/programs to a file on exit, read on start. We’ll consider this if time allows, as it adds realism (the user’s work persists). At least within one run, memory persists already.
* **Testing memory**: We will test that we can fill the memory to the limit and see an error. For instance, create a program that is 24000 characters to fill RAM and see that next allocation fails. Also test archiving to ensure the logic moves usage from RAM to archive accordingly if we implement that.

By adding these memory and battery features, the emulator not only calculates like a TI-84 but also behaves a bit like a physical device (you have to manage memory and worry about battery). This is indeed more fun and educational. We will document these behaviors in the README so users know it's intentional and how to, say, reset the battery or memory.

## 7. Visual and Usability Enhancements

We aim to polish the emulator’s responsiveness and visuals beyond just layout:

* **Eliminate Screen Flicker**: As analyzed, the flicker likely comes from redundant screen updates and multiple `SDL_RenderPresent` calls. We will refactor the rendering loop to draw everything then present once per frame. Additionally, we can use **double buffering** properly (SDL\_Renderer is double-buffered by default when using SDL\_RENDERER\_PRESENTVSYNC or similar). We should ensure vsync is enabled to avoid tearing (we might request it in SDL\_CreateRenderer flags, or rely on default).
* **Efficient Rendering**: We will only update parts of the screen that need redrawing. However, given our relatively simple graphics, redrawing the whole window each frame isn’t too heavy. But if we can identify that only the LCD text changed (not the buttons), we could in theory only redraw the LCD area (and buttons static). But with SDL renderer, it's not straightforward to only update a portion without manually controlling present regions. Simpler is to redraw all but it’s fine on modern systems. The main overhead is re-rendering text surfaces each time. We can optimize:

  * The button labels are static; we can render each label to a texture once at init (or first use) and just copy the textures every frame instead of rendering TTF each time. This caching can improve performance and reduce flicker from re-rendering text. We can store a dictionary of label -> SDL\_Texture for buttons. Same for mode menu texts, etc., which change rarely.
  * The screen text (the calculator output) does change, so those will be rendered each time there's a change. But we can manage that: only render new characters or lines when they update instead of every frame. But since the content could update every keypress, we might still rerender the current line often. It's acceptable.
* **Button Press Feedback**: To improve usability, highlight or animate buttons on press:

  * For example, when a key is pressed (via keyboard or mouse), briefly draw the button in a brighter color or with an outline. If using the mouse, we could even implement a visual depress (e.g., move it 1px down/right to simulate depth).
  * This helps the user see that their input was received. Especially for mouse clicks, it should already show because the click itself is visible, but for keyboard it's nice to see which on-screen button corresponds.
  * Implementation: we can have a function `flash_button(label)` that finds the button coordinates by label and inverts color for a short time. Or simpler, next frame draw it differently and then revert. This might require knowing which label corresponds to which SDL\_Keycode, which we have in our mapping.
* **Keyboard mapping improvements**: Ensure that every calculator key has a corresponding PC key or combination. For example:

  * Number and basic ops are obvious (0-9, + - \* /).
  * The ENTER can be Enter/Return on keyboard.
  * For keys like Y=, we could map function keys: e.g., F1 = Y=, F2 = WINDOW, F3 = ZOOM, F4 = TRACE, F5 = GRAPH (this is a common mapping many emulators use).
  * Mode could map to perhaps F6 or the Esc key? Actually, Esc we are using for Quit (2nd+MODE) which is a bit conflicting. Alternatively, we can map Esc to the actual MODE key (to open mode menu) and have another key for Quit. However, \[2nd]\[MODE] = Quit is akin to escape in behavior. We might choose:

    * Esc = Quit (to exit menus), because that’s intuitive for PC users.
    * Then how to press MODE from PC? Maybe Tab or something? Or we could require the user press the actual sequence 2nd then Mode on the emulator itself (via keys: e.g., map PC key for 2nd, maybe the `\` backslash key as 2nd, and Alpha to maybe right-Shift or something, though using Shift might conflict with typing). We have to pick keys that don’t conflict with normal text entry:

      * Perhaps map `Ctrl` key to act as 2nd, and `Alt` to Alpha mode toggle. Or specific letter keys: e.g., pressing the Backquote (\`) could toggle 2nd, and maybe the quote (') for Alpha, etc. This could be documented. Simpler: use function keys:
      * F6 for 2nd, F7 for Alpha, F8 for Mode (just an idea). Or letter keys: for instance, 'q' we currently mapped as the \[quit] button left of 1. Actually in code 'q' was used as the label for that key which calls handle\_q\_button() to exit program. We likely will remove that 'q' key from UI (since it's not on real TI-84; they had Quit as a function of 2nd+Mode, not a dedicated key, the code had a 'q' button for convenience).
    * We will drop the special 'q' exit button from UI (it was drawn left of 1 in code). Instead, use a key like Esc or a menu in UI to exit emulator.
  * We’ll define a mapping scheme and put it in README/help. Possibly:

    * PC Esc = 2nd+MODE (Quit to Home or exit menus)
    * PC F1-F5 = Y=, Window, Zoom, Trace, Graph
    * PC F6 = 2nd, F7 = Alpha (toggle), F8 = Mode (open mode menu), F9 = Vars perhaps, F10 = no use or custom.
    * Or use other keys: e.g., `Page Up/Down` for zoom in/out or something.
      It's somewhat arbitrary; the user can also just click on the on-screen buttons if unsure.
  * We will implement these by capturing those SDL\_Keycodes and calling the respective handlers.
* **Cursor and Input Robustness**: Our input editing should be improved:

  * Right now, `cursor_position` and insertion/deletion are handled, but we might want to allow moving the cursor left/right through the input line (e.g., to insert or delete in middle). The code doesn’t currently support left/right arrow moving the cursor on the current line (it only uses left/right for other things). We can implement this: if on home screen input (not a menu) and left arrow pressed, decrement cursor\_position (but not below 0), and right arrow increment (not beyond end of line). Update cursor accordingly. Also, make sure new characters insert at the cursor position (this requires shifting text to right when typing in middle). Currently `append_to_expression` always adds at end. We will need a new function to insert at cursor: if cursor\_position not at end, we shift the tail and insert. This is more advanced text editing but will make it feel more like the real calc, where you can move along the input to edit.
  * Similarly, allow DEL to delete the character at cursor (like TI’s DEL removes the char under the cursor, shifting left). Our `handle_del_button` as written actually deletes the char to the left of cursor (backspace behavior). TI-84 has separate keys: DEL (deletes at cursor) and Backspace (doesn’t exist; instead, you use left then DEL to remove a char to left). We might be conflating behaviors. We should adjust:

    * We can interpret our DEL key as TI’s DEL (delete at cursor). That means if cursor\_position < end of line, remove that char. If cursor at end (after last char), then a DEL acts like backspace.
    * Or we implement both: maybe map the PC Backspace key to do backspace (delete left) and make the on-screen DEL button do delete at cursor. That could confuse, but maybe fine.
    * Alternatively, since TI doesn’t have a separate backspace, users might expect DEL to remove preceding char if at end, which is natural. We can implement: if cursor\_position > 0 and (cursor at end or next char is null), then DEL will backspace. Otherwise, DEL will delete the char at cursor. This mimics TI behavior (where pressing DEL at end of line effectively backspaces).
    * We will update `handle_del_button` accordingly to handle both cases.
  * **Input buffer overflow**: Our LINE\_LENGTH is 256, which is plenty. We just ensure not to overflow when adding. The code checks length < LINE\_LENGTH - 1 in append, so okay. We will keep those safeguards.
  * **Expression parsing edge cases**: The math parser should handle negative numbers better as noted (we will integrate unary minus without requiring "neg"). Possibly allow implicit multiplication (the code already inserts '*' if a number is followed by a letter function). We might need to handle implied multiplication between parentheses and numbers as well (like 2(3+4) should parse as 2*(3+4)). That can be added: when a number or closing parenthesis is followed by an open parenthesis, or a number followed by a letter (function) as they did. We should extend that to variables: e.g., `2A` -> `2*A`. So if a digit/letter is followed by a letter or a digit without operator, insert \*.

    * We will test a variety of inputs to ensure the parser covers them (like `-3^2` should handle as -(3^2) ideally yielding -9; our current parser might treat '-' as binary minus if not careful).
  * **Prevent crashes**: We will audit all array indexing and pointer usage. For example:

    * In `evaluate_expression`, the stacks of size 100 might overflow if an expression is too complex (100 tokens). We can increase these to, say, 256 to be safe. Or dynamically allocate as vector if needed.
    * The function names stack is 100x10 char, which is okay, but if a user types an unknown long name it could overflow 10; we can truncate or increase to maybe 20.
    * In screen buffer, ensure current\_line index wraps correctly. They used modulo with MAX\_LINES which effectively wraps and overwrites old lines. We might prefer a scrolling approach. Perhaps simpler: use a larger history (like 50 lines) and have an index for top of screen for display. But that adds complexity to scroll. The wrap method means oldest gets overwritten when history full, which is acceptable for an emulator if we can't scroll up anyway. We could increase MAX\_LINES to 20 so it takes longer to overwrite. It's an arbitrary choice. Scrolling history with up key would be nice (like the TI does allow viewing past entries beyond screen). If ambitious, we could maintain a list of past entries beyond the visible MAX\_LINES and let up/down scroll through them. This might be too much detail; we might just keep the circular buffer but as a larger circular buffer. Let's say 50 entries.
    * We'll ensure writing to `screen_buffer` always null-terminates properly (the code does).
* **Testing usability**: We will test sequences like entering long expressions, using 2nd/Alpha in combination, navigating menus and quitting them, etc., to ensure the user experience is smooth and no weird behavior (like keys doing something in the wrong mode).
* **On-Screen indicators**: In addition to the cursor symbol changes for 2nd/Alpha, we might display small indicators for shifted states. For instance, when 2ND is pressed, maybe highlight the 2ND button on UI until next key. When ALPHA lock is on, maybe light up the ALPHA button (the image shows an "ALOCK" indicator in some models). We can mimic that by, say, drawing the ALPHA button in a different shade when locked. This gives feedback that alpha is locked.
* **Error messages**: Currently division by zero prints "Error: Division by zero" to console. We should convey errors to the user via the calculator display. On TI-84, errors like division by zero result in an "ERR\:DIVIDE BY 0" message and the option to Goto or Quit. We might not implement the menu, but at least print "ERR: DIVIDE BY 0" on the screen when it happens. The math\_engine can set an error flag or return a special value. We can detect that and push an "Error" to the screen. Possibly also not add it to history but show it in the current line.
  If implementing fully, after an error TI returns to input prompt with that line. We can simulate simpler: just print "Error" as a result line. For now, something is better than silent console log.
* **Speed**: The emulator should run efficiently. Our operations are not heavy (except perhaps graphing can be). Graphing we should be careful: plotting each pixel for each function might be slow in Python, but in C with reasonable loops it should be fine, especially given typical window size \~280x130. That’s \~36k pixels, for maybe up to 10 functions, \~360k point evaluations – in C that’s okay if using simple math. We can optimize by skipping drawing if function out of range, etc.
* **Threading**: Not needed; everything can be done in main thread given the interactive nature and SDL event handling.

After these improvements, the emulator should feel responsive and user-friendly, with visual cues for modes and pressed keys, minimal flicker, and correct handling of input editing and errors, much like using the real calculator.

## 8. Enhanced Math Engine and Parser

The math engine (`math_engine.c`) will be extended to support more of the TI-84’s capabilities, especially those accessed via the MATH, PRGM, and APPS menus. Key enhancements:

* **Additional Functions and Operations**: We will add support for advanced functions such as:

  * **Factorial (!)** – In the TI-84, factorial is accessed via MATH -> PRB -> 4:!. We can implement factorial in our math engine. Because our numbers are doubles, factorial on large numbers can overflow; we might limit to integer values up to maybe 20! or so (since 20! \~ 2.4e18 which fits in 64-bit, but beyond that double loses integer precision). We can detect if the argument is near integer and do a loop or use tgamma if available. But simpler: if x is not an integer or negative, return an error or, if possible, handle non-integer factorial (gamma function) – TI doesn’t support non-integer factorial by default, it errors. We’ll mimic that (only non-negative integers allowed).
  * **Combination (nCr) and Permutation (nPr)** – Also in MATH->PRB menu. We implement as functions in math\_engine: e.g., `nPr(n, r)` = n!/(n-r)! and `nCr(n, r)` = n!/(r!(n-r)!). We must ensure to handle as integers. If arguments are not integers, either floor them or error. TI expects integer inputs for these.
  * **Power functions**: We have `^` already. Maybe add an `x√y` (y-th root of x) which is just x^(1/y). But TI’s MATH menu has a cube root function and arbitrary root. We can support entering something like `∛(` and interpret as ^(1/3), etc., or directly check for a token.
  * **Trigonometric inverses and hyperbolics**: sin⁻¹, cos⁻¹, tan⁻¹ (i.e., arcsin, arccos, arctan). These could be accessed via 2ND + sin, etc. We can implement them easily using asin, acos, atan. We’ll need to add them to evaluate\_function: e.g., if func == "sin⁻¹" or maybe we use "arcsin" as token. How to input? Possibly the user would press 2ND+SIN and we insert something like "asin(" into the expression. Or we use the same "sin(" but set a flag for inverse? Simpler to insert "arcsin(" string. We'll map 2ND+SIN to that. The math parser can then identify "arcsin" and call asin (after converting degrees if needed). Similarly cos, tan.
  * **Hyperbolic (sinh, cosh, tanh)** maybe not commonly used in TI-84, but TI-84 has them in catalog. We can skip unless desired.
  * **Logarithms**: We have log (base 10) and ln implemented. We might add **exponential** function (e^x) as it's above the LN key on TI (2ND + LN is e^x). We can implement 2ND+LN inserts "e^(". The parser can treat "e" as constant if followed by ^, or simply implement a function exp(. Actually easier: when user presses 2ND+LN, we insert "exp(" string and in evaluate\_function handle "exp" by returning exp(value).
  * **10^x**: 2ND+LOG is 10^x. Similarly implement, or it can be seen as pow(10, x). We can handle it as a special case or insert "10^(".
  * **Square and reciprocal**: The code already had buttons "x^2" and "X^-1" that append "^2" and "^neg1" (they actually did "^neg1"). We should refine that: better to insert "^(-1)" for reciprocal. They used a hacky string "^neg1" and presumably the parser sees "neg" and makes it negative? Actually, their parser looks for "neg" or '~~' to set negation flag. So "^neg1" would be interpreted as ^, then -1. That works but is kludgy. We can simplify: when X^-1 is pressed, just insert "^-1" (and perhaps ensure it gets parsed correctly as exponent -1). The parser would treat '-' as binary minus if something before it, which might break (it would do exponent first then minus? Actually, if we insert "^-1" directly into the expression string, when parsing, at the ^ operator it will then read -1 as val2 with negation flag maybe working since they have code handling "neg" keyword or a '~~'. But since they specifically check for "neg" or '\~', just having "-" might not mark negation in their logic. We might adjust the parser to handle an operator followed by a minus sign as a negation of the number).

    * Perhaps easier: modify `append_to_expression_string("^2")` to actually insert "^2". For X^-1, call it to insert "^-1". Then fix parser to interpret that properly. Alternatively, treat X^-1 as a function "recip(" to avoid confusion and implement recip(x)=1/x in evaluate\_function. But we'll likely just handle it by parser logic for now.
  * **Angle conversions**: The APPS->ANGLE menu on TI has functions like ° (degree symbol) to denote an angle in degree, and conversions between deg<->rad. We could implement the degree symbol as just a no-op (or marker) since if we are in radian mode and someone puts 30°, TI would convert that to radians internally. This is advanced, might skip.
  * **Other built-ins**: Possibly absolute value (abs) – this is in the math catalog. We could support abs( easily via fabs.
  * **Conditional and bitwise ops**: TI-BASIC supports logic but not needed for calculation aside from in programs. We might skip implementing things like AND, OR, etc., except maybe the Test menu yields expressions like 1=2 which results in 0 or 1. We can implement equality and inequality operations:

    * The Test menu keys (2ND+MATH etc.) produce tokens like "=", "<", ">" etc. If a user enters an expression like `5=5`, TI returns 1 (true). We can make our evaluate\_expression handle comparisons by evaluating to 1 or 0. That means extending the parser to recognize relational operators and compute them with proper precedence (these are typically lowest precedence, evaluated after the rest). For simplicity, we might evaluate any relation at the end after evaluating both sides.
    * This is perhaps not crucial unless we want to test programs with conditions. But since it's a listed feature to use PRGM, maybe implement at least `=` and `≠` (not equal), `<`, `>`, `≤`, `≥`. We can add those in the parser by checking for those symbols (maybe treat them similarly to how ^ is handled, but lower precedence).
    * We will likely need to decide on a syntax for not equal – TI uses a symbol. We might just use "≠" as char if we can, or "<>" could be alternative. We could cheat: when the user picks ≠ from Test menu, insert "!=" in the string, and have parser map "!=" to not equal. Or insert a special char like "\~" meaning not equal (since they used \~ for negation maybe conflict).
    * This might be an advanced addition but would make the Test menu functional (e.g., `3<5` yields 1).
  * **ANS**: Already covered, implement an Ans token. In evaluate\_expression, if we encounter the token "Ans" (we can choose to store it as e.g. just 'A'... but better treat "Ans" distinctly), we replace it with the last answer value. We may incorporate this by checking if the expression equals "Ans" or contains "Ans". Possibly handle as part of function/variable detection: if isalpha and matches "Ans", return last\_answer. We’ll add that in the parser loop.
  * **Variables**: The parser currently doesn’t handle single-letter variables in expressions, but we will add that. For any alphabetic character that is not part of a recognized function name, we interpret it as a variable reference. E.g., if expression contains "A", we fetch variable A’s value. We'll have a table for variables (A-Z). Implementation: in the parsing loop, when we see an alpha:

    * If it forms a known function (sin, cos, etc.), we handle that as currently.
    * If it's a single letter or an unrecognized sequence, if length==1, treat as variable. If longer (like a weird input "AB"), we could error or treat as variable name (TI doesn’t allow multi-letter var names except Ans, and function names).
    * So likely, if one letter, and not a function, we push that variable’s value. If variable not set yet, default 0 or maybe treat as 0 (TI would treat uninitialized as 0 I think).
  * **Implicit multiplication**: As noted, improve detection: e.g., number followed by `(`, variable followed by `(`, `)` followed by number or letter, etc., all should insert a multiply. We can add conditions in the parser loop for those scenarios. The code already did a little for number->alpha. We’ll extend similarly for other combos.
* **Safety in Parser**: After adding features, we will carefully test the parser for various inputs to avoid infinite loops or crashes:

  * Ensure parenthesis counting is correct (the code uses stacks and pops on `)`; seems fine).
  * Division by zero handling is in divide() (prints error and returns 0). We might instead propagate an error state. Simpler: we could set a global error flag when division by zero occurs, then skip further calc and return some special value or Nan. Alternatively, return HUGE\_VAL or so. But printing a message and returning 0 might suffice and then we handle it by printing an error message.
  * Very large exponent or factorial might overflow double -> could return INF or so; TI would give an Overflow error. We can check after calculation if result is huge and set an error for overflow.
  * We might implement error codes enumerations to differentiate error types if needed for message, but not necessary.
* **Programming Commands**: The PRGM menu on TI has commands (Input, Disp, If, Then, etc.). We are not implementing a full interpreter. However, for partial functionality:

  * We can allow simple program commands like `Disp` to display a value. If a user runs a program with `Disp 5`, we could just output 5. Implementing a full parser for TI-BASIC is a big project. Instead, we might implement a mini-language: e.g., if a program is stored, when executed we can interpret a very limited set of commands by scanning the program string:

    * e.g., detect `Disp` -> print to screen,
    * `Pause` -> maybe wait for a key,
    * basic loops or condition maybe skip.
      This is quite complex and might be considered out of scope for now, but at least one can create a trivial program that calculates something using stored variables or inputs.
  * Alternatively, we could cheat: treat any program as a sequence of expressions separated by newlines. When "executed", just evaluate each expression in order and the last expression's result is shown (or all results shown line by line). TI-BASIC is line-oriented so that might actually work for simple cases. For example, a program:

    ```
    5→A
    6→B
    A+B
    ```

    We can parse each line: first two store values, last line computes A+B. We output the result (11). This covers simple calculation programs.
    For actual output, TI uses `Disp` to print values during program execution. We might just automatically display results of any expression line that isn't a store or assignment (like how the home screen works). It's a simplification but gives some program capability.
  * We will not fully implement control flow or prompts due to time, but ensure at least math in programs works and they can store to variables and use them.
* **Integration with UI**: The new functions will need to be accessible via the UI:

  * If we added factorial, the user needs a way to input it. That might be through the MATH->PRB menu or the catalog. Possibly we'll have a key combination. But likely easiest: the catalog or a menu.
  * We will populate the MATH->PRB menu with nPr, nCr, ! so user can select them. Similarly 2ND+LN and 2ND+LOG for e^x and 10^x, etc., via those key presses.
  * Also, if they type letters in alpha that correspond to variable names, that goes into expressions.
  * So basically, ensure our input system can input needed tokens (we might have to allow insertion of the character '!' or others; our current `append_to_expression_string` can handle multi-char sequences).
* **Testing**: We’ll test new engine features:

  * Trig in rad vs deg mode (set mode, compute sin(90) in deg -> should get 1).
  * Factorial and nPr/nCr with various inputs.
  * Storing and using variables in expressions (A, B, etc.).
  * Ans usage in successive calculations (e.g., 5+5, then do Ans\*2, should get 20).
  * Error cases: sqrt(-1) (TI gives non-real error in real mode; we might not implement complex, so we should catch and report error), log(0) or log(-) (domain error), etc.
  * Very large exponent or factorial to see if we handle overflow gracefully.
  * Program execution: a simple program and see if results correct.

This extended math engine moves the emulator closer to real TI-84 functionality, allowing complex calculations and use of stored data, not just basic arithmetic.

## 9. Security and Robustness Audit

We will perform a thorough audit of the code to eliminate unsafe practices, memory issues, and improve overall stability:

* **Remove Unused Variables/Code**: For instance, in `main.c` the variable `calculate` was defined but never meaningfully used (just an example snippet). We will remove such remnants. Any debug prints that are not needed will be either removed or wrapped in a debug flag. Unused functions (if any) will be removed to keep code clean.
* **Buffer Overflows**: We will scrutinize all uses of arrays and string functions:

  * The `screen_buffer[MAX_LINES][LINE_LENGTH]`: All writes to this should ensure not exceeding LINE\_LENGTH. The `append_to_expression` and `append_to_expression_string` currently ensure by checking length, which is good. We will maintain those checks when modifying those functions for insertion logic. We will use `strncat` or ensure manual null termination as done.
  * In `handle_del_button`, ensure the loop copying characters doesn’t go out of bounds. It iterates `for(i = cursor-1; i < len; i++) screen_buffer[i] = screen_buffer[i+1];`. If cursor\_position is at len (end), i starts at len-1 and goes to len-1 (copy null over last char?), which is okay. If cursor\_position == 0 (shouldn’t enter loop). Looks okay. We will test edge cases where cursor at line start and DEL pressed (should do nothing safely).
  * `evaluate_expression` stacks: as mentioned, size 100 might be a risk. If a user inputs an expression with many operations (like 50 + signs, 50 numbers, etc.), it could overflow if >100 tokens. We can enlarge these to, say, 256. Or dynamically allocate with `malloc` based on input length. Simpler: since LINE\_LENGTH is 256, the max tokens likely < 256, so stack of 256 is safe. We'll set size to 256 to be safe.
  * Copying function names with `strcpy(func_stack[++func_top], func)`: If function name is >9 chars, this will overflow the 10 char buffer. Our functions like "arcsin" are 5, "recip" 5, fine. If user typed a random long word, parser would treat it as function until non-alpha breaks or end. If it's >9, it will overflow. We should limit function name length to, say, 9 as they had, but to be safe, we will do `if(j>=9) { break or mark error }` in that loop. Or increase char size to maybe 16.
  * If we allow multi-letter variables (which TI does not, aside from Ans), that could confuse parser as it might think it's a function. But we won't allow multi-letter user variables except Ans.
* **Memory Leaks**: We need to ensure all SDL resources allocated are freed:

  * We have `close_sdl()` which frees font, renderer, window. We should make sure any textures or surfaces we allocate persistently are freed. The current code frees surfaces and textures right after using them for each draw, so no leak there, but if we cache textures for button labels, we need to free those on exit.
  * Also, if we create any dynamic memory (like program list, etc.), free them on exit (or implement proper cleanup in `close_sdl` or separate function).
  * The program likely doesn’t run extremely long or allocate huge amounts aside from user data, but good practice to free everything.
* **Input Handling Robustness**: Ensure that unexpected inputs don’t crash:

  * For example, an SDL\_KEYDOWN event for a key we didn’t handle in the switch will currently do nothing. That’s fine. But what if some text input events come (SDL\_TEXTINPUT) – we are not using that; we rely on SDL\_KEYDOWN directly. That’s okay as long as we know which keys to handle.
  * Mouse clicks outside any button area currently do nothing. That’s fine, just ignored. We might want to guard that if no button matched, do nothing (the code falls through, doing nothing, which is fine).
  * If window is closed (SDL\_QUIT), we set quit=1 and break loop; that leads to `close_sdl()` and exit, which is handled.
  * If the user resizes to a very small window, some positions might get negative if we try to render logically? If using logical size scaling, it will just scale down, which might be fine. We should test extreme resizing.
* **No Crash on Long Operations**: Graphing or large factorial might cause a hang or slow response. We might consider adding an escape for long computations (like pressing ON could interrupt a drawing or calculation). Real TI has a feature where ON can break a running program or drawing. We could simulate that if we spawn heavy tasks, but since our operations likely complete quickly, might skip.

  * But if someone does 50! which is \~3.0414e64, our factorial loop might be fine (50 iterations, trivial). If someone does something crazy like sin(sin(sin(... recursive), or a huge power, it might be a bit slow but should still finish. The parser is not recursive except via stack, which is iterative essentially.
* **Debouncing and multiple events**: We will ensure the main loop delay is such that we don’t overwhelm CPU but also not too laggy. The current SDL\_Delay(100) gives \~10 FPS. We might lower it to, say, 16ms (60 FPS) for smoother display (especially if doing button flash animations). 60 FPS might be overkill, but we can try 30 FPS (delay \~33ms). Actually, using SDL\_WaitEvent vs PollEvent with delay might be better: We could remove the fixed delay and let the loop run as events come, and maybe put `SDL_Delay(10)` to avoid busy loop. Or since we might include vsync in renderer, after present if vsync is on it caps to monitor refresh automatically.

  * We should test CPU usage; if minimal, no need for large delays.
  * We’ll implement key repeat logic if needed (but might rely on SDL for now).
* **Thread Safety**: Everything is single-threaded here, so no concurrency issues.
* **Security**: Since this is an offline app, we mainly consider not executing arbitrary code or exposing something. The user can input formulas which we evaluate safely within our code (no code injection risk except if we made a scripting feature, which we don't beyond our program interpreter which is custom). So low risk there.

  * Still, if someone tries to input extremely large numbers or weird characters, we handle them gracefully (perhaps ignoring unknown characters or printing error).
  * We should ensure that reading any file or environment isn’t done (we don't plan to, aside font file path which is constant).
* **Robustness**:

  * We will include plenty of assertions or sanity checks during development. For example, assert that `value_top` never goes out of bounds in parser, etc.
  * After adding many features, test each in combination (like using 2nd and alpha in various orders, using menus and then calculating, etc.).
  * The program’s exit via `handle_q_button()` calls `exit(0)` after `close_sdl()`. That should be fine. Alternatively, we could set quit=1 and let main return normally. But exit is okay for a small program.
  * Make sure memory free code is executed in all exit paths (like if user clicks window X (SDL\_QUIT) or uses our internal exit).
  * One potential memory bug: If user closes the window (SDL\_QUIT) while in a menu, `handle_input` will set quit=1 and break loop, calling close\_sdl. That’s fine even if in menu.
* **Cleanup debugging prints**: Many `printf` in math\_engine (for every operation, etc.). We will likely remove or disable these because they slow down calculation and clutter output. We might keep some behind a debug flag.

  * Alternatively, we can route them to a log file if needed, or a debug console.
* **Modern C standards**: Ensure to compile with warnings (`-Wall -Wextra`) to catch any suspicious code. Fix all warnings (like unused variables, implicit declarations, etc.). This will catch any places we might misuse strings or not return value, etc.
* **SDL errors**: Check the return of SDL\_Init, TTF\_Init, etc., already done with prints. We might also check the result of creating renderer with accelerated flag; if fails, try software as fallback. Also, if TTF font load fails, perhaps try a fallback font or error out gracefully with message advising to install fonts.
* **Overall Stability**: After all changes, run the emulator for a while performing various tasks to see if any crashes or strange behavior (like memory growing, etc.). Use tools like valgrind if possible to catch memory leaks or invalid memory access.

By addressing these points, we ensure the emulator is not only feature-rich but also reliable and safe to use without crashing or corrupting data, even with unusual inputs.

## 10. Documentation Updates (README.md)

Finally, we will create a comprehensive **README.md** to document the project. The README will serve as a user manual and developer guide:

Key sections in README.md:

* **Project Overview**: A brief introduction to the TI-84 emulator, its purpose, and supported features. We’ll mention that it fully replicates the TI-84 Plus functionality including graphing, programming, etc., and is written in C using SDL2.

* **Build Instructions**: Step-by-step on how to compile the emulator on a Linux system:

  * List any dependencies: SDL2, SDL2\_ttf (with versions if needed).
  * Example:

    ```
    sudo apt-get install libsdl2-dev libsdl2-ttf-dev
    make
    ```

    This should produce `ti84emu` (for instance).
  * Note that no additional libraries are needed (assuming we stick to just SDL2\_ttf).
  * If on Windows or Mac, perhaps instruct to use appropriate SDL dev setup or mention it's untested on those (depending on scope).

* **Usage Instructions**: How to run the emulator and what keys to use:

  * Show the syntax: `./ti84emu [options]`. Explain `--help` and `--ui` flags and any others (sound, etc.).
  * Provide an example: \`./ti84emu --ui TI-84+SE... continuing **README.md** contents:

* **Usage Instructions (continued)**: We will detail the **PC keyboard mapping** to calculator keys. For instance:

  * Numeric keys 0-9 correspond to calculator 0-9.
  * `+ - * /` correspond to the calculator's `+ - × ÷` keys.
  * `Enter` (or `Return`) corresponds to the calculator **ENTER** key.
  * Arrow keys correspond to the calculator’s arrow keys.
  * **Esc** on PC will be mapped to the calculator’s \[QUIT] function (i.e., 2nd + MODE to exit menus or break execution).
  * Function keys F1-F5 could be mapped to \[Y=], \[WINDOW], \[ZOOM], \[TRACE], \[GRAPH] respectively for convenience.
  * Keys like **Tab** or others can map to 2ND or ALPHA if we choose (we will specify exactly which in the README; e.g., maybe `F6` = 2ND, `F7` = ALPHA toggle).
  * We will also note that the user can click on the on-screen buttons if they prefer.

* **Features**: We enumerate all major features implemented: e.g. *“Supports all standard calculator operations (trig, logs, powers, etc.), graphing of functions, programming, statistical calculations, variable storage, etc.”* Each feature can be a bullet with a brief example. For instance:

  * Graphing: *“Plot up to 10 functions. Use F1-F5 or on-screen buttons to access Y= editor, set window, and graph. Trace the graph with arrow keys.”*
  * Programming: *“Create and edit programs with the PRGM menu. Supports basic commands (Disp, simple expressions, control flow limited).”*
  * etc.

* **Simulated Battery & Memory**: Document that the emulator simulates battery drain and memory limits for realism. Explain how the battery indicator works and how to disable this via `--no-battery`. Also explain memory: e.g. *“By default, the emulator simulates 24KB RAM and 480KB Archive (TI-84 Plus). Use the Memory menu (2nd + MEM) to check and reset memory. All standard variables (A-Z, list, etc.) are supported.”*

* **Differences from Real TI-84**: We will be transparent about any known limitations or differences. For example:

  * *“The emulator currently does not support the TI’s assembly programs or Applications fully (the APPS menu provides a list but apps aren’t actually executed).”*
  * *“The calculator’s programming language is implemented for basic commands but some complex TI-BASIC commands may not work.”*
  * *“No support for complex numbers (all calculations are real-valued).”* (if we indeed skip complex).
  * *“The graph display may not be pixel-perfect identical to a TI-84, but functionality is equivalent.”*
  * etc.

* **Controls and Shortcuts**: Any special emulator-only shortcuts, e.g., *“Pressing F12 resets the calculator (clears memory and battery).”* (If we add such a thing).

* **Examples**: Provide a few usage examples to help new users:

  * Calculate something: *“Example: to compute 5√(2) on the emulator: press 5, MATH, select √(, 2, ) then ENTER. Or directly type 'sqrt(2)' if using keyboard.”*
  * Graph example: *“Example: to graph y = sin(x): press Y=, type ‘sin(X)’ on Y1, press GRAPH.”*
  * Programming example: *“Example: to create a program that adds two numbers: ...”* and show steps.

* **Building/Contributing**: Encourage contributions or mention how the code is organized now (which files correspond to which functionality, summarizing our modular structure). This is helpful for future maintenance.

* **References**: We can include a reference section linking to TI’s official guidebook and any resources (like perhaps credit SDL). For example, *“This emulator was built by referencing the official TI-84 Plus Guidebook for accurate behavior.”* (We will not include the bracket citations in the actual README text, but mention the source in a normal way or as a link).

* **License**: If not specified, we might add an open source license or note usage restrictions, depending on original code licensing (the prompt doesn't specify one, but we should clarify usage rights if needed).

By providing this README, users and developers will have clear instructions and information about the emulator. The README will essentially serve as both user manual and project documentation, fulfilling the requirement for documentation of features, usage, and models.

---

With all the above changes implemented, we will have transformed the partial skeleton into a **fully functional, production-quality TI-84 Plus emulator in C/SDL2**. All calculator keys and features are operational, the UI is accurate and resizable, the internal architecture is modular and maintainable, and the emulator behaves much like a real TI-84 Plus (even emulating memory limits and battery life for an extra touch of realism). The build system is simplified and the project is well-documented. This fulfills each of the objectives:

1. *Complete functionality emulation* – every key and menu works (2nd, ALPHA, MODE, math menus, etc.), including multi-key sequences and secondary functions.
2. *Modular architecture* – code split into logical modules (display, input, menus, math engine, etc.), allowing easier extension or model changes.
3. *UI overhaul* – the layout and appearance now match the TI-84 Plus series, with dynamic scaling and a selectable model skin.
4. *Build system* – single Makefile in root building all sources, minimal dependencies.
5. *CLI & config* – implemented `--help` (with usage info referencing TI documentation) and `--ui` for model selection, plus other toggles via a unified config module.
6. *Memory & battery* – simulated 24KB RAM and battery with low-battery warnings, configurable in code or via flags.
7. *Enhancements* – flicker eliminated, input editing improved, keypress feedback added, etc., making the emulator smoother to use.
8. *Math engine* – extended to handle advanced calculator functions (factorial, nPr/nCr, variables, Ans, and more), closely mirroring TI-84's capabilities.
9. *Robustness* – code audited for safety (no buffer overflows, proper memory cleanup) and stability under edge cases.
10. *Documentation* – a comprehensive README provides all information needed to use and understand the emulator.

We will test the final program thoroughly with various calculations, graph plots, and scenario uses (like writing a small program on it, toggling modes, etc.) to ensure it meets the production-quality standard. The result is a faithful TI-84 Plus emulator experience on Linux, implemented in clean C code.

