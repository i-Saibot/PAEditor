<div align="center">

# 🛠️ PAEditor

**Desktop editor for attachments (objects on a skin)**<br>
3D viewport · projects · export · animations · custom models

[![release](https://img.shields.io/github/v/release/i-Saibot/PAEditor?include_prereleases)](https://github.com/i-Saibot/PAEditor/releases)
[![downloads](https://img.shields.io/github/downloads/i-Saibot/PAEditor/total)](https://github.com/i-Saibot/PAEditor/releases)
[![license](https://img.shields.io/github/license/i-Saibot/PAEditor)](LICENSE)
![Stars](https://img.shields.io/github/stars/i-Saibot/PAEditor)

</div>

---

<p align="center">
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/main.gif" width="600" alt="PAEditor demo">
</p>

---

🌐 **Languages:** Беларускі, Български, English, Español, Bahasa Indonesia, Italiano, Polski, Português, Русский, Română, Српски, Türkçe, Українська, Tiếng Việt

---

> [!IMPORTANT]
> **Old projects:** move everything from `scriptfiles/project` to `projects` in the working directory.

---

## ✨ Features

| Feature | Details |
|---|---|
| **Projects** | Create, load, export |
| **Attachments** | Select in the scene or list (`Ctrl` / `Shift` for multiple); `RMB` menu: comment, duplicate, symmetry, delete |
| **Skins** | `<` / `>` or `Skin list`, Standard and Models tabs; `RMB` changes skin and exports |
| **Objects** | By ID or parameter string, favorites, standard and custom models |
| **Symmetry** | Mirror to the opposite bone, invert `X` `Y` `Z` `R` `XY` `YZ` `ZX` |
| **Animations** | Timeline, speed, `In place` |

### Controls

 | `LMB` | `RMB` + `WASD/QE` | `Shift` | `MMB` | Wheel |
|:---:|:---:|:---:|:---:|:---:|
| Select / rotate | Fly | Fly faster | Pan | Zoom |

---

## 🧢 Custom skins and objects

**Step 1.** Put your models into the `models` folder, either way:

<table>
<tr><th>Separate files</th><th>Archive</th></tr>
<tr>
<td>
<pre>
models/
├── .objects.ide
├── .skins.ide
├── myhat.dff
├── myhat.txd
├── myskin.dff
└── myskin.txd
</pre>
</td>
<td valign="top">
<pre>
models/
├── .objects.ide
├── .skins.ide
└── myskins.img
</pre>
</td>
</tr>
</table>

**Step 2.** Describe your models, one line per model. File names are written without extensions.

**Objects**, file `.objects.ide`. There are two ways to add an object, use **one of them** for each model:

```text
# Option 1: short (ID, dff_name, txd_name)
20500, myhat, myhat

# Option 2: with draw distance and flags (ID, dff_name, txd_name, draw_distance, flags)
20501, myglasses, myglasses, 100, 0
```

**Skins**, file `.skins.ide`. There are also two ways, use **one of them** for each skin:

```text
# Option 1: short (ID, dff_name, txd_name)
20001, myskin, myskin

# Option 2: full line, same format as in peds.ide
20002, myskin2, myskin2, CIVMALE, STAT_STREET_GUY, man, 0, 0, man, 1, 4, PED_TYPE_GEN, VOICE_GEN_MALE01, VOICE_GEN_MALE01
```

---

<details>
<summary><h3 style="display:inline">📸 Screenshots</h3></summary>

#### Main window

<p align="center">
<a href="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/1.png"><img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/1.png" width="49%" alt="Screenshot 1"></a>
<a href="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/2.png"><img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/2.png" width="49%" alt="Screenshot 2"></a>
</p>

<p align="center">
<a href="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/6.png"><img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/6.png" width="49%" alt="Screenshot 6"></a>
<a href="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/9.png"><img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/9.png" width="49%" alt="Screenshot 9"></a>
</p>

#### Objects

<p align="center">
<a href="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/3.png"><img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/3.png" height="320" alt="Screenshot 3"></a>
<a href="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/4.png"><img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/4.png" height="320" alt="Screenshot 4"></a>
<a href="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/5.png"><img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/5.png" height="320" alt="Screenshot 5"></a>
</p>

#### Skins

<p align="center">
<a href="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/7.png"><img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/7.png" height="340" alt="Screenshot 7"></a>
<a href="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/8.png"><img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/8.png" height="340" alt="Screenshot 8"></a>
<a href="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/12.png"><img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/12.png" height="340" alt="Screenshot 12"></a>
</p>

#### Palette, animations, symmetry

<p align="center">
<a href="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/10.png"><img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/10.png" height="230" alt="Screenshot 10"></a>
<a href="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/11.png"><img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/11.png" height="230" alt="Screenshot 11"></a>
<a href="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/13.png"><img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/13.png" height="230" alt="Screenshot 13"></a>
</p>

#### In game

<p align="center">
<a href="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/14.png"><img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/14.png" width="80%" alt="Screenshot 14: in game"></a>
</p>

</details>

<br>

<details>
<summary><b>Old version</b></summary>

<br>

The goal was to develop an editor for attaching objects (PAEditor) with a user-friendly interface.

**Interface language:** `English` `Русский` `Українська` `Беларускі` `Português`

### Start
- `To start working, you need to press the Y key.`
- `You can create a project and upload it. (The project is automatically saved.)`

### Commands

| Command | Description |
|---|---|
| `/headmove` | Enable/disable character's head rotation |
| `/setweather` | Set weather |
| `/settime` | Set time |
| `/obj` | Create an object for viewing |
| `/dellobj` | Delete the object for viewing |

### Buttons

| Button | Action |
|---|---|
| `Manage` | **LMB:** open a dialog with created processes<br>**RMB:** open a dialog for selecting multiple processes simultaneously |
| `Export` | Export your project to a file. Path: `scriptfiles > project > export` |
| `New` | **LMB:** create a new process<br>**RMB:** open a menu for manual input of the process |
| `Delete` | Delete the current attachment |
| `Dublicate` | Duplicate the current attachment |
| `Objects` | **LMB:** enter, add, or open a list of objects (added objects are saved)<br>**RMB:** open the list of objects |
| `Bone/Note` | **LMB:** change bone for the current process<br>**RMB:** change comment for the current process |
| `Symmetry` | Mirror current object symmetrically and move to opposite bone |
| `Edit` | **LMB:** edit object through the normal interface<br>**RMB:** edit object through the new interface<br>To move an object in the new interface, hold its icon with LMB and drag up, down, right, or left<br>To set a value manually in the new interface, right-click on the shortcut |
| `Colors` | **LMB:** enter, add, or open a list of colors (added colors are saved)<br>**RMB:** open the list of colors |
| `Camera Move` | Enable/disable camera rotation in the quick access panel |
| `Animation` | Set an animation and add it to the list (added animations are saved) |
| `Clear Anim` | Clear the current animation |
| `Prev & Next Skin` | **LMB:** quick skin switching<br>**RMB:** quick skin switching and automatic project export |
| `Skin` | Set a skin |

### Preview

<p align="center">
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/9fYuZ3Q.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/9jiURlQ.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/9sWAdxadf.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/9xwfwfZ2q.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/BuNrENW.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/E1XuuaE.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/FXN1u5c.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/IHiZg3p.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/K4EO5VW.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/PT9D3TU.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/PtHTkHf.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/Ylx3cHn.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/dVDn74g.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/gJkKEv7.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/k7AsLeR.png" width="160" alt="PAEditor Preview"/>
<img src="https://raw.githubusercontent.com/i-Saibot/PAEditor/main/imgs/wLuEMlY.png" width="160" alt="PAEditor Preview"/>
</p>

</details>
