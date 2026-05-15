

- sail code: add a comment before each instruction in cpu_instruction.sail
  * exact list of instruction handled by the clause
  * hexa value for each instruction

- interface:
  * better key mapping
  * print key mapping on screen
  * automatic keys for ! " # $ % & < > ^ ? etc
    in this mode SDL records the keys pressed and pipeline 2 key pressed
  * when sail quit, SDL must be notify and a modal quit window must be display
