import cv2
import argparse
import os

parser = argparse.ArgumentParser(
                    prog='Frame extractor',
                    description='Simple script wich converts video into set of frames')
parser.add_argument('input_file')
parser.add_argument('output_folder') 
args = parser.parse_args()

if (not os.path.isdir(args.output_folder)):
  print("Provided folder does not exist")
  exit(1)

vidcap = cv2.VideoCapture(args.input_file)
success,image = vidcap.read()
count = 0
while success:
  isSaved =cv2.imwrite(args.output_folder + "/" + "%d.jpg" % count, image)
  success,image = vidcap.read()
  count += 1
print("Frames extracted: ", count)
