#include "Menu.h"
#include <string.h>
#include "OriginalSound.h"

using namespace std;


void Menu::add(MenuItem * mi)
{
  if (currentItem < 0)
    currentItem = 0;
  if ((mi->getLabel()).length() > maxLabelLength)
    maxLabelLength = (mi->getLabel()).length();
  items.push_back(mi);
}


int Menu::execute(InputState *is, std::stack<Menu *> &s)
{
  SDL_Rect rect;
  const char * label;
  ScreenFont * font;
  static bool spacePressed = false;
  static bool fullscreenEnter = false;
  static bool PrevUp = false;
  static bool PrevDown = false;

#ifdef AUDIO
  const int previousItem = currentItem;
#endif

  // Up
  if (is->getKeyState()[SDL_SCANCODE_UP]) {
    if (!PrevUp) {
      if (currentItem > 0) {
        currentItem--;
      } else {
        currentItem=(int)(items.size()-1);
      }
      PrevUp = true;
    }
  } else
    PrevUp =false;

  // Down
  if (is->getKeyState()[SDL_SCANCODE_DOWN]) {
    if (!PrevDown) {
      if (currentItem < (int)(items.size()-1)) {
        currentItem++;
      } else {
        currentItem=0;
      }
      PrevDown = true;
    }
  } else
    PrevDown = false;

  // draw menu items labels
  rect.y = configuration.CEILING + configuration.env.h/100;
  for ( unsigned int it = 0; it < items.size(); it++ ) {
    std::string slabel = items[it]->getLabel();
    label = slabel.c_str();
    rect.x = (configuration.env.w / 2) -
      strlen(label)*(cga->charWidth())/2; // UGLY
    if (it == (unsigned int) currentItem)
      font = cgaInv;
    else
      font = cga;
    font->printXY(screen, &rect, items[it]->getLabel().c_str());
    rect.y += font->charHeight();
  }
  
  // Alt+Enter belongs to the global fullscreen shortcut, not menu activation.
  // Keep suppressing Return if Alt is released before Return.
  const Uint8 *keys = is->getKeyState();
  bool enter = keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_KP_ENTER];
  if (enter && (keys[SDL_SCANCODE_LALT] || keys[SDL_SCANCODE_RALT]))
    fullscreenEnter = true;
  if (fullscreenEnter) {
    if (!enter) fullscreenEnter = false;
    spacePressed = false;
    return 0;
  }

#ifdef AUDIO
  if (currentItem != previousItem &&
      !spacePressed && !enter && !keys[SDL_SCANCODE_SPACE])
    playOriginalMenuPulse();
#endif

  // call the execute method of the current item, if an event occurred
  if ( (is->getKeyState()[SDL_SCANCODE_SPACE]) ||
       (is->getKeyState()[SDL_SCANCODE_RETURN]) ) {
    spacePressed = true;
  }
  if ( spacePressed && !(is->getKeyState()[SDL_SCANCODE_SPACE]) &&
       !(is->getKeyState()[SDL_SCANCODE_RETURN]) ) {
    spacePressed = false;
    return items[currentItem]->execute(s);
  }
  return 0;
}

