# Copies the model lists, the README, the documentation and the licenses from FROM to TO, the folder of the program.
file(GLOB lists "${FROM}/models*.json")
file(COPY ${lists} "${FROM}/README.md" "${FROM}/docs" "${FROM}/licenses" DESTINATION "${TO}")
file(COPY_FILE "${FROM}/LICENSE" "${TO}/licenses/LICENSE.txt" ONLY_IF_DIFFERENT)
