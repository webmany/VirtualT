TDOCK.CO                4/7/14
========                ======

This is a Beta release of the TDock VGA driver for the 
Beta Release of the TDock VGA emulation in VirtualT v1.7.

This currently only works with M100 / T102 emulation modes.

To run:

1. Load the TDOCK.CO file to the VirtualT emulation.

2. Set the Display size to 2x.  Right now, the TDock window 
   size is set based on this setting, and it must be 2x.  This
   will change later so TDock has it's own setting for 
   magnification.

3. Go into BASIC and type:

   clear 256,62400
   loadm "tdock.co"
   call 62400,1

4. Now the TDock screen can be enabled / disabled from BASIC
   using the standard BASIC "SCREEN" command:

   screen 1,0     - Enable external screen, no FKey line
   screen 1,1     - Enable external screen, with FKey line
   screen 0       - Enable internal LCD

5. Set the width to 80 characters using the WIDTH command:

   width 80
   width 40

6. I have included the following two example apps for
   displaying colors:

   cchart.ba - Tokenized BASIC file to show all colors
   cpall.ba  - Tokenized BASIC file with a different
               view of just the 216 color chart.
   bkgnd.ba  - Tokenized BASIC file that lets you set
               the background (and foreground) colors
               using Linux color names.  To keep either
               the background or the foreground color
               the same, enter '-' for that color.  For 
               a list of supported colors, type

               help,0

               To clear the screen, type:

               cls,0

               Example:

               Bkgnd,foregnd? red,white
               Bkgnd,foregnd? dark red,-
               Bkgnd,foregnd? -,yellow
               Bkgnd,foregnd? help,0

 
Have fun!

Ken

