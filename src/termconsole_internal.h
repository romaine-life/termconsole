// What termconsole's files share, and what its tests reach.
#ifndef TERMCONSOLE_INTERNAL_H
#define TERMCONSOLE_INTERNAL_H

#include "../include/termconsole.h"

#include <language.h>

// A palette row's label (what is shown and searched) and its action, split at the first tab; a row
// with no tab is all label, with an empty action.
void termconsole_row_split(str row, str *label, str *action);
// The action of the row the picker answered, appended to picked; nothing for a cancel. An id that
// names no row is an error.
STATUS enum status termconsole_picked(const struct lang_picker_answer *answer, const str *rows, size_t count,
                                      struct buf *picked, struct error *err);

#endif
