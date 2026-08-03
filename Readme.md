# LunaROSE

LunaROSE is a custom iROSE-based project featuring new gameplay systems, server-controlled content, and various client improvements.

## Features and Improvements

### 1. Monster Database

**Added:** An in-game Monster Database.

The Monster Database allows players to view detailed information about monsters directly inside the game client.

![Monster Database](images/monster-database.png)

---

### 2. Custom Bag and Box System

**Added:** A custom bag and box reward system controlled entirely by the server.

The contents and rewards of bags and boxes can be configured server-side without requiring additional client-side changes.

![Custom Bag and Box System](images/custom-bag-system.png)

---

### 3. Upgrade Window Progress Bar Fix

**Fixed:** The upgrade window now displays progress bar updates correctly during the upgrade process.

---

### 4. Offline Vending

**Added:** An offline vending system.

Players can keep their personal shop active after disconnecting from the game, allowing other players to continue purchasing their items while they are offline.

![Offline Vending](images/offline-vending.png)

---

### 5. Custom Bought and Sold Messages

**Added:** Custom notifications for purchased and sold items.

Players now receive clearer messages when they purchase an item or when an item is sold through their personal shop.

![Custom Bought Message](images/custom-bought-message.png)

![Custom Sold Message](images/custom-sold-message.png)

---

### 6. Custom Bag and Box Tooltips

**Added:** Custom tooltips for bags and boxes.

The tooltip displays the number of possible reward items and includes a hint explaining how to open the bag preview interface.

![Custom Bag Tooltip](images/custom-bag-tooltip.png)

---

### 7. Bag Preview Interface

**Added:** A new preview interface for bags and boxes.

Players can preview the possible rewards inside a bag or box before opening it.

![Bag Preview](images/bag-preview.png)

---

### 8. Improved Item Tooltips

**Improved:** Item tooltip appearance and readability.

Tooltip labels are now easier to distinguish, and empty gem sockets display a dedicated description.

![Improved Item Tooltips](images/improved-item-tooltips.png)

---

### 9. Improved Skill Window and Tooltips

**Improved:** Skill window usability and tooltip readability.

Skill tooltips now have a clearer appearance, and the skill window hides the plus button when a skill has reached its maximum level.

![Improved Skill Window and Tooltips](images/improved-skill-window-and-tooltips.png)


---


### 10. Player Titles

**Added:** A player title system with unlockable and selectable titles.

Players can choose an unlocked title from the Character Information window. The active title is shown below the character name, is visible to nearby players, and remains saved after relogging.

Players can select `None` to remove their active title. Staff-only titles are excluded from the normal title list.

![Player titles](images/player-titles.png)


---


### 11. Item Linking

**Added:** An item linking system for chat messages and item notifications.

Players can link items directly in chat, allowing other players to view the item's details and attributes by hovering over the linked item.

Item links are supported in normal chat, party chat, shouts, item pickup messages, purchase messages, and personal shop sold messages.

![Item Linking](images/item-link.png)


---


### 12. [BUG FIX] Object colissions

**Fixed:** Incorrect collision detection around map objects.

Players could previously be blocked by large invisible collision areas surrounding certain .ZMS objects, preventing them from approaching or moving normally around the visible model.

The incorrect mesh-to-sphere collision check has been disabled, allowing players to move closer to objects while preserving the map’s existing object collision boundaries.