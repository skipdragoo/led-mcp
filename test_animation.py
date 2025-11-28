"""
Simple Python script to test the play_animation function.
This generates the frame data and shows how to call it.
"""

# Frame 1: All Red
frame1 = [[255, 0, 0] for _ in range(60)]

# Frame 2: All Orange
frame2 = [[255, 128, 0] for _ in range(60)]

# Frame 3: All Yellow
frame3 = [[255, 255, 0] for _ in range(60)]

# Frame 4: All Green
frame4 = [[0, 255, 0] for _ in range(60)]

# Frame 5: All Blue
frame5 = [[0, 0, 255] for _ in range(60)]

# Combine into frames list
test_frames = [frame1, frame2, frame3, frame4, frame5]

# To test via MCP, Claude would call:
# play_animation(frames=test_frames, fps=10, loop=True)

print("5-frame color transition animation ready!")
print("Colors: Red -> Orange -> Yellow -> Green -> Blue")
print(f"Total frames: {len(test_frames)}")
print(f"LEDs per frame: {len(test_frames[0])}")
print("\nTo use with MCP, call:")
print("play_animation(frames=test_frames, fps=10, loop=True)")
