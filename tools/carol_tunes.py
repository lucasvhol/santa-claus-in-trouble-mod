"""The old carols, note by note, for {Name first-last} in tools/scores (compose.py: carol()).

name: (key, eighths in a bar, who wrote it, the melody in ABC with an eighth as the unit). All their writers died long ago. Typed from memory and
checked for the length of the bars only; nobody has compared them with a printed source yet.
"""
TUNES = {
    "Jingle Bells": ("G", 8, "James Pierpont, 1857",
        "D2B2A2G2|D6DD|D2B2A2G2|E8|E2c2B2A2|F8|d2d2c2A2|B8|D2B2A2G2|D8|D2B2A2G2|E6E2|E2c2B2A2|d2d2d2d2|e2d2c2A2|G4d4|B2B2B4|B2B2B4|B2d2G3A|"
        "B8|c2c2c3c|c2B2B2BB|B2A2A2B2|A4d4|B2B2B4|B2B2B4|B2d2G3A|B8|c2c2c3c|c2B2B2BB|d2d2c2A2|G8"),
    "Deck the Halls": ("F", 8, "Welsh traditional, 16th century",
        "c3BA2G2|F2G2A2F2|GABGA3G|F2E2F4|c3BA2G2|F2G2A2F2|GABGA3G|F2E2F4|G3AB2G2|A3Bc2G2|A=Bc2def2|e2d2c4|c3BA2G2|F2G2A2F2|ddddc3B|A2G2F4"),
    "Joy to the World": ("D", 4, "Lowell Mason, 1839",
        "d2c3/2B/2|A3G|F2E2|D3A|B3B|c3c|d3d|dcBA|A3/2G/2Fd|dcBA|A3/2G/2FF|FFFF/2G/2|A3G/2F/2|EEEE/2F/2|G3F/2E/2|Dd2B|A3/2G/2FG|F2E2|D4"),
    "O Christmas Tree": ("F", 6, "German folk tune",
        "z4C2|F3/2F/2F2G2|A3/2A/2A3A|GAB2E2|G2F2C2|F3/2F/2F2G2|A3/2A/2A3A|GAB2E2|G2F2zc|cAd3c|cBB3B|BGc3B|BAA2C2|F3/2F/2F2G2|A3/2A/2A3A|"
        "GAB2E2|G2F2z2"),
    "Silent Night": ("C", 6, "Franz Xaver Gruber, 1818",
        "G3/2A/2GE3|G3/2A/2GE3|d2dB3|c2cG3|A2Ac3/2B/2A|G3/2A/2GE3|A2Ac3/2B/2A|G3/2A/2GE3|d2df3/2d/2B|c3e3|c3/2G/2EG3/2F/2D|C6"),
    "We Wish You a Merry Christmas": ("G", 6, "English traditional",
        "z4D2|G2GAGF|E2E2E2|A2ABAG|F2D2D2|B2BcBA|G2E2DD|E2A2F2|G4D2|G2G2G2|F4F2|G2F2E2|D4A2|B2A2G2|d2D2DD|E2A2F2|G4z2"),
    "God Rest Ye Merry Gentlemen": ("Em", 8, "English traditional",
        "z6E2|E2B2B2A2|G2F2E2D2|E2F2G2A2|B6E2|E2B2B2A2|G2F2E2D2|E2F2G2A2|B6B2|c2A2B2c2|d2e2B2A2|G2E2F2G2|A4G2A2|B4c2B2|B2A2G2F2|E4GFE2|"
        "A4G2A2|B2c2d2e2|B2A2G2F2|E6z2"),
    "Angels We Have Heard on High": ("F", 8, "French traditional",
        "A2A2A2c2|c3BA4|A2G2A2c2|A3GF4|A2A2A2c2|c3BA4|A2G2A2c2|A3GF4|c4dcBA|B4cBAG|A4BAGF|G3CC4|F2G2A2B2|A4G4|c4dcBA|B4cBAG|A4BAGF|G3CC4|"
        "F2G2A2B2|A4G4|F8"),
    "The First Noel": ("D", 6, "English (Cornish) traditional",
        "z4FE|D3EFG|A4Bc|d2c2B2|A4Bc|d2c2B2|A2B2c2|d2A2G2|F4FE|D3EFG|A4Bc|d2c2B2|A4Bc|d2c2B2|A2B2c2|d2A2G2|F4FE|D3EFG|A4dc|B4B2|A6|d2c2B2|"
        "A2B2c2|d2A2G2|F4z2"),
    "O Come All Ye Faithful": ("G", 8, "John Francis Wade, c. 1743",
        "z6G2|G4D2G2|A4D4|B2A2B2c2|B4A2G2|G4F2E2|F2G2A2B2|F4E3D|D6z2|d4c2B2|c4B4|A2B2G2A2|F3ED2G2|G2F2G2A2|G4D2B2|B2A2B2c2|B4A2B2|c2B2A2G2|"
        "F4G2c2|B4A3G|G6z2"),
    "Good King Wenceslas": ("G", 8, "Piae Cantiones, 1582",
        "G2G2G2A2|G2G2D4|E2D2E2F2|G4G4|G2G2G2A2|G2G2D4|E2D2E2F2|G4G4|d2c2B2A2|B2A2G4|E2D2E2F2|G4G4|D2D2E2F2|G2G2A4|d2c2B2A2|G4c4|G8"),
    "Hark the Herald Angels Sing": ("G", 8, "Felix Mendelssohn, 1840",
        "D2G2G3F|G2B2B2A2|d2d2d3c|B2A2B4|D2G2G3F|G2B2B2A2|d2A2A3F|F2E2D4|d2d2d2G2|c2B2B2A2|d2d2d2G2|c2B2B2A2|e2e2e2d2|c2B2c4|A2Bcd3G|G2A2B4|"
        "e3ee2d2|c2B2c4|A2Bcd3G|G2A2G4"),
    "We Three Kings": ("Em", 6, "John Henry Hopkins Jr., 1857",
        "B2AG2E|FGFE3|B2AG2E|FGFE3|G2GA2A|B2BdcB|ABAG2F|E6|F3A3|G2GG2D|G2EG3|G2GG2D|G2EG3|G2GA2B|c2BA2B|G2GG2D|G2EG3"),
    "Jolly Old Saint Nicholas": ("G", 8, "American, 19th century",
        "B2B2B2B2|A2A2A4|G2G2G2G2|B8|E2E2E2E2|D2D2G4|A2G2A2B2|A8|B2B2B2B2|A2A2A4|G2G2G2G2|B8|E2E2E2E2|D2D2G4|A2G2A2B2|G8"),
    "Greensleeves": ("Em", 6, "English, 16th century",
        "z5E|G2AB3/2^c/2B|A2FD3/2E/2F|G2EE3/2^D/2E|F2^DB,2E|G2AB3/2^c/2B|A2FD3/2E/2F|G3/2F/2E^D3/2^C/2^D|E3E3|d3d3/2^c/2B|A2FD3/2E/2F|"
        "G2EE3/2^D/2E|F2^DB,3|d3d3/2^c/2B|A2FD3/2E/2F|G3/2F/2E^D3/2^C/2^D|E6"),
    "I Saw Three Ships": ("G", 6, "English traditional",
        "z5D|G2GA2B|d2BA2c|B2GG2B|A2FD2D|G2GA2B|d2BA2c|B2GGAB|A3G3"),
    "O Come O Come Emmanuel": ("Em", 8, "French, 15th century",
        "z6E2|G2B2B2B2|A2c2B2A2|G6A2|B2G2E2G2|A2F2E2D2|E6A2|A2E2E2F2|G4F2E2|D6G2|A2B2B2B2|A2c2B2A2|G6d2|d6B2|B6B2|A2c2B2A2|G6A2|B2G2E2G2|"
        "A2F2E2D2|E8"),
    "Auld Lang Syne": ("G", 8, "Scottish traditional",
        "z6D2|G3GG2B2|A3GA2B2|G3GB2d2|e6e2|d3BB2G2|A3GA2B2|G3EE2D2|G6e2|d3BB2G2|A3GA2e2|d3BB2d2|e6e2|d3BB2G2|A3GA2B2|G3EE2D2|G8"),
    "Away in a Manger": ("F", 6, "James R. Murray, 1887",
        "z4c2|c3BA2|A2G2F2|F2E2D2|C4C2|C3DC2|C2G2E2|D2C2F2|A4c2|c3BA2|A2G2F2|F2E2D2|C4C2|B3AG2|A2G2F2|G2D2E2|F4z2"),
    "While Shepherds Watched": ("F", 8, "Winchester Old, 1592",
        "z6F2|A2A2G2F2|B2B2A2G2|A2c2c2=B2|c6c2|d2c2B2A2|G2F2E2A2|G2F2F2E2|F6z2"),
    "Santa Comes Tomorrow": ("C", 8, "French, 18th century (Ah! vous dirai-je, maman)",
        "C2C2G2G2|A2A2G4|F2F2E2E2|D2D2C4|G2G2F2F2|E2E2D4|G2G2F2F2|E2E2D4|C2C2G2G2|A2A2G4|F2F2E2E2|D2D2C4"),
    "Carol of the Bells": ("Em", 6, "Mykola Leontovych, 1916 (Ukrainian folk chant)",
        "G2FGE2|G2FGE2|G2FGE2|G2FGE2|G2FGE2|G2FGE2|G2FGE2|G2FGE2|B2ABG2|B2ABG2|B2ABG2|B2ABG2|B2ABG2|B2ABG2|B2ABG2|B2ABG2|e2deB2|e2deB2|"
        "e2deB2|e2deB2|e2d2c2|B2A2G2|F2G2A2|B6|G2FGE2|G2FGE2|G2FGE2|E6"),
    "Il Est Ne": ("G", 4, "French traditional, published 1862",
        "D2G2|G2BG|D2G2|G4|G2GA|B2cB|A2G2|AFD2|D2G2|G2BG|D2G2|G4|G2A2|B2cB|A2d2|G4|B2c2|d2cB|c2e2|d4|B2c2|d2ed|c2B2|B2A2|B2c2|d2cB|c2e2|d4|"
        "B2c2|d2ed|c2B2|A4|D2G2|G2BG|D2G2|G4|G2GA|B2cB|A2G2|AFD2|D2G2|G2BG|D2G2|G4|G2A2|B2cB|A2d2|G4"),
    "Softly Falls the Snow": ("G", 6, "Eduard Ebel, 1895 (Leise rieselt der Schnee)",
        "B2BABA|G5z|G2EGFE|D5z|A^GAcBA|G5z|A3/2E/2EFEF|G5z"),
    "Christmas Is Coming": ("C", 8, "English traditional round",
        "C2CDE2CC|EDEFG2z2|cGGGGAGF|E2D2C2GG|EGGGEGGG|CcBAG2GG|EGGGEGGG|A2B2c2z2"),
    "The Wexford Carol": ("G", 6, "Irish traditional",
        "z5D|GG/2F/2G3A|Bcd2zd|cBGD2E|=FG=F2zD|GG/2F/2G3A|Bcd2zB|cdBG2A|GGG2zG|G=fdc2A|_Bc_B3d/2c/2|B2/3A2/3G2/3GD2E|=FG=F2zD|GG/2F/2G3A|"
        "Bcd2zB|cdBG2A|GGG3z"),
    "Patapan": ("Gm", 8, "Burgundian traditional; words Bernard de La Monnoye, 1720",
        "z4G2G2|d2d2c2d2|B2ABc2A2|d4B4|A4A2B2|A2^F2G2A2|B4GABc|d4cdcB|A4A2B2|A2^F2G2A2|B2ABc2BA|d4A4|G8"),
    "In Dulci Jubilo": ("F", 6, "German, 14th century",
        "z4F2|F4F2|A4B2|c4d2|c6|F4F2|A4B2|c4d2|c6|c4d2|c4B2|A3BAG|F4F2|G4G2|A4G2|F4G2|A6|c4d2|c4B2|A3BAG|F4F2|G4G2|A4G2|F4G2|A6|D4D2|E4E2|"
        "FEFGAB|c6|A4A2|G4G2|F6|F4z2"),
    "Unto Us Is Born a Son": ("C", 8, "Piae Cantiones, 1582",
        "C2D2E2F2|E2D2C4|G2G2A2B2|c4c4|c2d2B2c2|A2G2G2E2|G2F2E2D2|C2D2E2F2|G2F2E2D2|C4C4"),
    "Coventry Carol": ("Gm", 6, "English, 16th century",
        "G2G2^F2|G4B2|A4G2|^F6|G2A2B2|c2A4|G6|G4d2|c4B2|A4B2|A4G2|^F6|G2^F2G2|c2A4|=B6"),
    "March of the Wooden Soldiers": ("D", 4, "Pyotr Ilyich Tchaikovsky, 1878 (Op. 39 No. 5)",
        "dzdz|B3/2^A/2Bz/2c/2|dzdz|B3/2^A/2Bz/2c/2|dzez|fzfz|gz/2f/2ez/2d/2|ez3|dzdz|B3/2^A/2Bz/2c/2|dzdz|B3/2^A/2Bz/2c/2|dzez|fzfz|"
        "ez/2d/2cz/2B/2|Az3|AzAz|_B3/2A/2_Bz/2^G/2|AzAz|_B3/2A/2_Bz/2^G/2|AzBz|czcz|dz/2c/2Bz/2A/2|^Gz3|AzAz|_B3/2A/2_Bz/2^G/2|AzAz|"
        "_B3/2A/2_Bz/2^G/2|AzBz|czcz|dz/2c/2Bz/2c/2|Az3|dzdz|B3/2^A/2Bz/2c/2|dzdz|B3/2^A/2Bz/2c/2|dzez|fzfz|gz/2f/2ez/2d/2|ez3|dzdz|"
        "B3/2^A/2Bz/2c/2|dzdz|B3/2^A/2Bz/2c/2|dzez|fzfz|ez/2^d/2ez/2f/2|dz3"),
    "Ring Little Bell": ("F", 4, "German traditional (Kling, Gloeckchen), 19th century",
        "c2AB|c/2d/2c/2d/2c2|B2Gc|A4|GGAF|A2G2|BBcG|B2A2|GGA=B|c2G2|Adc=B|d2c2|c2AB|c/2d/2c/2d/2c2|B2Gc|A4"),
    "Gloucestershire Wassail": ("G", 6, "English traditional",
        "z4D2|G4G2|G2A2B2|c2B2A2|B2d2d2|c2A2A2|A2B2c2|BAGAB2|A4c2|BAGABc|d4dc|B2G2B2|A4GA|B4AB|c4B2|A2G2F2|G4z2"),
    "Bring a Torch": ("G", 6, "French, 17th century",
        "d2GGFG|ABcB2A|d2GGFG|ABAG2z|d2ddcB|BAGG2F|EFGD2D|c2cB2A|G2zA2z|BcBA2d|B2AG2z|A2zBcB|A2dG3|Gz5"),
    "Ding Dong Merrily on High": ("Bb", 8, "Thoinot Arbeau, 1589",
        "B2B2cBAG|F6F2|G2B2B2A2|B4B4|B2B2cBAG|F6F2|G2B2B2A2|B4B4|f3edefd|e3dcdec|d3cBcdB|c3BABcA|B3AGABG|A3GF2F2|G2B2B2A2|B4B4"),
    "Quem Pastores": ("G", 6, "German, 14th century",
        "G4B2|d4B2|c2d2e2|d2A4|B2c2d2|c2B2A2|G4E2|F2D4|B4c2|d4e2|d4A2|B2G4|c4c2|B2A2G2|G2E2F2|G6"),
    "The Holly and the Ivy": ("G", 6, "English traditional",
        "z4G2|GGG2e2|d2B3G|GGG2e2|d4dc|BAG2BB|EED2GA|BcB2A2|G4zG|GGG2e2|d2B2GG|GGG2e2|d4dc|BAG2B2|EED2GA|BcB2A2|G4z2"),
    "Sweeter Ring the Bells": ("F", 6, "Thuringian folk melody, 19th century (Suesser die Glocken nie klingen)",
        "A3/2A/2AAGA|c3G3|G3/2G/2GGFG|A4z2|c3/2c/2ccAF|f3d3|c3/2d/2ccBG|F5z|G3/2G/2GAAA|c3/2B/2GA3|G3/2G/2GAAA|c3/2B/2GA3|c3/2B/2AAGF|f3d3|"
        "c3/2d/2ccBG|F5z"),
    "Come All Ye Shepherds": ("F", 6, "Bohemian traditional (Kommet, ihr Hirten)",
        "c2cAdB|c2cAdB|c2AcGA|F6|c2cAdB|c2cAdB|c2AcGA|F6|F2AFAc|F2AFGC|F2AFAc|F2AFGC|c2AcGA|F4z2"),
    "Resonet in Laudibus": ("F", 6, "German, 14th century",
        "c4A2|F4A2|c4d2|c6|c4A2|F4A2|c4d2|c6|B4B2|B4c2|B4A2|G4A2|c4A2|F4A2|G4F2|G4A2|F4E2|F6|c4A2|F4A2|c4d2|c6|c4A2|F4A2|c4d2|c6|B4B2|B4c2|"
        "B4A2|G4A2|c4A2|F4A2|G4F2|G4A2|F4E2|F6|c6|A6|c6|A6|F4G2|A4B2|A4G2|A6|F4G2|A4B2|A4G2|A4A2|F4E2|F6|c4c2|c4c2|f4e2|d4c2|f4e2|d4c2|"
        "c4=B2|c6|F4G2|A4B2|c4B2|A4G2|A4G2|F4E2|F6"),
    "Lo How a Rose": ("F", 8, "German, 1599; harmony Michael Praetorius, 1609",
        "z4c4|c2c2d2c2|c4A4|B4A2G2|G2F4E2|F4c4|c2c2d2c2|c4A4|B4A2G2|G2F4E2|F4z2A2|G2E2F2D2|C4z2c2|c2c2d2c2|c4A4|B4A2G2|G2F4E2|F4z4"),
    "O Holy Night": ("C", 8, "Adolphe Adam, 1847",
        "z2z3/2E/2E7/2G/2|G7/2G/2A3/2A/2F3/2A/2|c4Gz/2G/2E3/2D/2|C2E3/2F/2G2F3/2D/2|C4z4|z4E2E3/2E/2|G7/2G/2A3/2A/2F3/2A/2|"
        "c4Gz/2G/2^F3/2E/2|B2G3/2A/2B2c3/2B/2|E4z2z3/2G/2|G2A2D2G2|A3/2G/2c3/2E/2A2Gz/2G/2|G2A2D2G2|A3/2G/2c3/2E/2G3z|c6B3/2A/2|B15/2B/2|"
        "d11/2A/2A3/2A/2|c4c2z3/2c/2|e4d7/2G/2|c6B3/2A/2|G11/2G/2A3/2G/2|G6z3/2c/2|d15/2G/2|e6d2|c4B2c3/2d/2|c8"),
}
